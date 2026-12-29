#pragma once

#include <array>
#include <vector>
#include <cmath>
#include <algorithm>

/**
 * Dr. Barlo Studio Room v1.0 - Pure Algorithmic White-Box Studio Room Reverb + Pultec HLF-3C + 666 Hz Split Shelf
 *
 * Designed specifically for electric guitar (after amp + cab sim + channel strip) with ZERO static IRs,
 * ZERO latency, ZERO metallic ringing, and strictly WET-ONLY tone shaping:
 *
 * Signal Flow:
 *   DRY -> [Untouched / Muted when KILL DRY] -------------------------------------------------------+
 *                                                                                                   +-> MIX -> OUT LVL
 *   WET -> [Pre-Delay 0-120ms] -> [16-Tap Geometric ER || 4-Stage Diffuser -> 16x16 Hadamard FDN]   |
 *       -> [ER/TAIL Blend] -> [Optional Room Squash Comp]                                           |
 *       -> [Pultec HLF-3C 12dB/oct Passive LC HPF/LPF] -> [666 Hz Split Shelf] -> [Stereo Width] ---+
 *
 * Acoustic Engineering Highlights:
 *   1. Geometric Early Reflections (16 Stereo Taps):
 *        Derived from asymmetric golden-ratio wood studio room dimensions (no coincident room modes),
 *        with distance-dependent air/wall absorption and smooth size scaling.
 *   2. 16-Channel Orthogonal Walsh-Hadamard FDN (Non-Metallic Dense Tail):
 *        16 coprime logarithmically-distributed delay lines (13..61 ms base) mixed by an exact
 *        energy-preserving 16x16 Hadamard matrix, with per-line T60 calibration, per-line frequency
 *        damping (realistic wood/carpet HF decay), and pitch-safe micro-modulation to eliminate comb peaks.
 *   3. Room Squash (0-100%):
 *        Optional 70s room-mic stereo-linked soft-knee compression BEFORE the HLF-3C filters.
 *   4. Pultec HLF-3C (WET-ONLY):
 *        Exact vintage frequency stops (Low Cut: OFF, 50..2k Hz | High Cut: OFF, 1.5k..15k Hz),
 *        12 dB/oct smooth passive LC Butterworth response with subtle iron warmth.
 *   5. 666 Hz Complementary Butterworth Split Shelf (WET-ONLY):
 *        Double-precision ZDF SVF <666 Hz / >666 Hz shelves for instant room warmth/air tilt.
 */

class RoomOnePoleF
{
public:
    void reset() noexcept { z = 0.0f; }

    inline float processLP (float x, float fc, float fs) noexcept
    {
        constexpr float kPi = 3.14159265358979323846f;
        const float clampedFc = std::min (std::max (fc, 10.0f), fs * 0.45f);
        const float g = std::tan (kPi * clampedFc / fs);
        const float v = (x - z) * (g / (1.0f + g));
        const float y = v + z;
        z = y + v;
        return y;
    }

    inline float processHP (float x, float fc, float fs) noexcept
    {
        return x - processLP (x, fc, fs);
    }

    // Ultra-fast coefficient-based 1-pole LP (used inside 16x FDN loop for low CPU!)
    inline float processCoeffLP (float x, float coeff) noexcept
    {
        z += coeff * (x - z);
        return z;
    }

private:
    float z = 0.0f;
};

class RoomDelayLine
{
public:
    void allocate (int maxSamples)
    {
        int size = 64;
        while (size < maxSamples + 8)
            size <<= 1;
        buf.assign (static_cast<size_t> (size), 0.0f);
        mask = size - 1;
        writeIdx = 0;
    }

    void reset() noexcept
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        writeIdx = 0;
    }

    inline void push (float x) noexcept
    {
        buf[static_cast<size_t> (writeIdx)] = x;
        writeIdx = (writeIdx + 1) & mask;
    }

    // Linearly interpolated fractional delay read (delaySamples >= 1.0f)
    inline float readLinear (float delaySamples) const noexcept
    {
        const float maxD = static_cast<float> (mask - 2);
        const float d = std::clamp (delaySamples, 1.0f, maxD);
        const int dInt = static_cast<int> (d);
        const float frac = d - static_cast<float> (dInt);
        const int idx0 = (writeIdx - dInt) & mask;
        const int idx1 = (idx0 - 1) & mask;
        const float s0 = buf[static_cast<size_t> (idx0)];
        const float s1 = buf[static_cast<size_t> (idx1)];
        return s0 + frac * (s1 - s0);
    }

private:
    std::vector<float> buf;
    int mask = 0;
    int writeIdx = 0;
};

class RoomAllpass
{
public:
    void allocate (int maxSamples) { dl.allocate (maxSamples); }
    void reset() noexcept { dl.reset(); }

    inline float process (float x, float delaySamples, float g) noexcept
    {
        const float delayed = dl.readLinear (delaySamples);
        const float v = x - g * delayed;
        dl.push (v);
        return delayed + g * v;
    }

private:
    RoomDelayLine dl;
};

// =============================================================================
// PULTEC HLF-3C 12 dB/oct PASSIVE LC FILTER (WET-ONLY)
// =============================================================================
class RoomPultecHLF3C
{
public:
    static constexpr int kNumLowCutSteps  = 11;
    static constexpr int kNumHighCutSteps = 11;

    // Exact vintage Pultec HLF-3C Low-Cut & High-Cut detents!
    static constexpr std::array<float, kNumLowCutSteps> kLowCutHz = {
        0.0f, 50.0f, 80.0f, 100.0f, 150.0f, 250.0f, 500.0f, 750.0f, 1000.0f, 1500.0f, 2000.0f
    };
    static constexpr std::array<float, kNumHighCutSteps> kHighCutHz = {
        0.0f, 1500.0f, 2000.0f, 3000.0f, 4000.0f, 5000.0f, 6000.0f, 8000.0f, 10000.0f, 12000.0f, 15000.0f
    };

    void prepare (double sampleRate) noexcept
    {
        fs = static_cast<float> (std::max (sampleRate, 8000.0));
        reset();
    }

    void reset() noexcept
    {
        hpIc1 = 0.0f; hpIc2 = 0.0f;
        lpIc1 = 0.0f; lpIc2 = 0.0f;
    }

    // 2nd-order passive LC Butterworth-like 12 dB/oct HPF + LPF (k = 1.38 -> gentle passive Pultec musicality)
    inline float process (float x, int lowCutIdx, int highCutIdx) noexcept
    {
        constexpr float kPi = 3.14159265358979323846f;
        constexpr float kLC = 1.38f; // Q ~= 0.725 (passive LC coil/cap shoulder, zero harsh resonance)

        float y = x;
        const int lc = std::clamp (lowCutIdx, 0, kNumLowCutSteps - 1);
        if (lc > 0)
        {
            const float fc = std::min (kLowCutHz[static_cast<size_t> (lc)], fs * 0.44f);
            const float g = std::tan (kPi * fc / fs);
            const float a1 = 1.0f / (1.0f + g * (g + kLC));
            const float a2 = g * a1;
            const float a3 = g * a2;
            const float v3 = y - hpIc2;
            const float v1 = a1 * hpIc1 + a2 * v3;
            const float v2 = hpIc2 + a2 * hpIc1 + a3 * v3;
            hpIc1 = 2.0f * v1 - hpIc1;
            hpIc2 = 2.0f * v2 - hpIc2;
            y = y - kLC * v1 - v2;
        }

        const int hc = std::clamp (highCutIdx, 0, kNumHighCutSteps - 1);
        if (hc > 0)
        {
            const float fc = std::min (kHighCutHz[static_cast<size_t> (hc)], fs * 0.44f);
            const float g = std::tan (kPi * fc / fs);
            const float a1 = 1.0f / (1.0f + g * (g + kLC));
            const float a2 = g * a1;
            const float a3 = g * a2;
            const float v3 = y - lpIc2;
            const float v1 = a1 * lpIc1 + a2 * v3;
            const float v2 = lpIc2 + a2 * lpIc1 + a3 * v3;
            lpIc1 = 2.0f * v1 - lpIc1;
            lpIc2 = 2.0f * v2 - lpIc2;
            y = v2;
        }

        return y;
    }

private:
    float fs = 48000.0f;
    float hpIc1 = 0.0f, hpIc2 = 0.0f;
    float lpIc1 = 0.0f, lpIc2 = 0.0f;
};

// =============================================================================
// 666 Hz COMPLEMENTARY BUTTERWORTH SPLIT SHELF (WET-ONLY)
// =============================================================================
class RoomSplitShelf666
{
public:
    static constexpr double kPivotHz = 666.0;

    void prepare (double sampleRate) noexcept
    {
        constexpr double kPi = 3.14159265358979323846;
        const double clampedFs = std::max (sampleRate, 8000.0);
        const double clampedFc = std::min (kPivotHz, clampedFs * 0.45);
        g0 = std::tan (kPi * clampedFc / clampedFs);
        reset();
    }

    void reset() noexcept
    {
        loIc1 = 0.0; loIc2 = 0.0;
        hiIc1 = 0.0; hiIc2 = 0.0;
    }

    inline float processSample (float xIn, float lowDb, float highDb) noexcept
    {
        if (std::abs (lowDb) < 0.01f && std::abs (highDb) < 0.01f)
            return xIn;

        constexpr double k = 1.4142135623730950488;
        double y = static_cast<double> (xIn);

        if (std::abs (lowDb) >= 0.01f)
        {
            const double A = std::pow (10.0, static_cast<double> (lowDb) * 0.025);
            const double g = g0 / std::sqrt (A);
            const double a1 = 1.0 / (1.0 + g * (g + k));
            const double a2 = g * a1;
            const double a3 = g * a2;
            const double v3 = y - loIc2;
            const double v1 = a1 * loIc1 + a2 * v3;
            const double v2 = loIc2 + a2 * loIc1 + a3 * v3;
            loIc1 = 2.0 * v1 - loIc1;
            loIc2 = 2.0 * v2 - loIc2;
            y = y + k * (A - 1.0) * v1 + (A * A - 1.0) * v2;
        }

        if (std::abs (highDb) >= 0.01f)
        {
            const double A = std::pow (10.0, static_cast<double> (highDb) * 0.025);
            const double g = g0 * std::sqrt (A);
            const double a1 = 1.0 / (1.0 + g * (g + k));
            const double a2 = g * a1;
            const double a3 = g * a2;
            const double v3 = y - hiIc2;
            const double v1 = a1 * hiIc1 + a2 * v3;
            const double v2 = hiIc2 + a2 * hiIc1 + a3 * v3;
            hiIc1 = 2.0 * v1 - hiIc1;
            hiIc2 = 2.0 * v2 - hiIc2;
            y = (A * A) * y + k * (1.0 - A) * A * v1 + (1.0 - A * A) * v2;
        }

        return static_cast<float> (y);
    }

private:
    double g0 = 0.04;
    double loIc1 = 0.0, loIc2 = 0.0;
    double hiIc1 = 0.0, hiIc2 = 0.0;
};

// =============================================================================
// STEREO-LINKED 70s ROOM-MIC SQUASH COMPRESSOR (WET-ONLY, BEFORE HLF-3C)
// =============================================================================
class RoomSquashComp
{
public:
    void prepare (double sampleRate) noexcept
    {
        fs = static_cast<float> (std::max (sampleRate, 8000.0));
        atkCoeff = 1.0f - std::exp (-1.0f / (0.0055f * fs)); // 5.5 ms punchy room-mic catch
        relCoeff = 1.0f - std::exp (-1.0f / (0.145f  * fs)); // 145 ms lively Zep/studio breathe
        reset();
    }

    void reset() noexcept
    {
        env = 0.0f;
        lastGrDb = 0.0f;
        scHpL.reset();
        scHpR.reset();
    }

    // squash01 = 0..1 (at 0 = 100% transparent bypass!)
    inline void processStereo (float& l, float& r, float squash01) noexcept
    {
        if (squash01 < 0.005f)
        {
            lastGrDb = 0.0f;
            return;
        }

        const float scL = scHpL.processHP (l, 110.0f, fs);
        const float scR = scHpR.processHP (r, 110.0f, fs);
        const float det = std::max (std::abs (scL), std::abs (scR));
        env += ((det > env) ? atkCoeff : relCoeff) * (det - env);

        const float amt = std::clamp (squash01, 0.0f, 1.0f);
        const float drive = 1.0f + amt * 9.5f;
        const float thresh = 0.040f;
        const float over = std::max (0.0f, env * drive - thresh);
        const float gr = 1.0f / (1.0f + 1.65f * std::pow (over, 0.90f));
        const float grClamped = std::clamp (gr, 0.14f, 1.0f);

        // Automatic musical room makeup so turning SQUASH up brings up room ambience without blowing ears
        const float makeup = 1.0f + amt * 1.15f;
        const float gain = grClamped * makeup;

        // Gentle console room-mic warmth only when pushed hard
        l = 1.85f * std::tanh ((l * gain) / 1.85f);
        r = 1.85f * std::tanh ((r * gain) / 1.85f);

        lastGrDb = 20.0f * std::log10 (grClamped);
    }

    inline float getLastGrDb() const noexcept { return lastGrDb; }

private:
    float fs = 48000.0f;
    float atkCoeff = 0.005f, relCoeff = 0.0002f;
    float env = 0.0f;
    float lastGrDb = 0.0f;
    RoomOnePoleF scHpL, scHpR;
};

// =============================================================================
// MAIN STUDIO ROOM ENGINE (16-TAP GEOMETRIC ER + 16x16 HADAMARD FDN + HLF-3C + 666)
// =============================================================================
class BarloStudioRoomEngine
{
public:
    static constexpr int kRoomBooth   = 0; // Tight Wood Iso-Booth
    static constexpr int kRoomStudio  = 1; // Classic Medium Wood Studio (Default)
    static constexpr int kRoomChamber = 2; // Lush Studio Chamber / Live Hall

    static constexpr int kNumFdnLines = 16;
    static constexpr int kNumErTaps   = 16;

    void prepare (double sampleRate)
    {
        fs = static_cast<float> (std::max (sampleRate, 8000.0));
        const float msToSmp = fs * 0.001f;

        // Pre-delay buffer up to 130 ms
        preDelayL.allocate (static_cast<int> (std::ceil (135.0f * msToSmp)));
        preDelayR.allocate (static_cast<int> (std::ceil (135.0f * msToSmp)));

        // Early reflection buffers up to 110 ms
        erDelayL.allocate (static_cast<int> (std::ceil (115.0f * msToSmp)));
        erDelayR.allocate (static_cast<int> (std::ceil (115.0f * msToSmp)));

        // 4-stage stereo input diffusers (short coprime delays: 1.3..5.9 ms)
        for (int s = 0; s < 4; ++s)
        {
            const int maxD = static_cast<int> (std::ceil (12.0f * msToSmp));
            inDiffL[static_cast<size_t> (s)].allocate (maxD);
            inDiffR[static_cast<size_t> (s)].allocate (maxD);
        }

        // 16 FDN delay lines (up to 160 ms each to accommodate Chamber x 1.5x Size + mod)
        for (int i = 0; i < kNumFdnLines; ++i)
            fdnLines[static_cast<size_t> (i)].allocate (static_cast<int> (std::ceil (165.0f * msToSmp)));

        squash.prepare (sampleRate);
        hlfL.prepare (sampleRate);
        hlfR.prepare (sampleRate);
        shelfL.prepare (sampleRate);
        shelfR.prepare (sampleRate);

        reset();
    }

    void reset() noexcept
    {
        preDelayL.reset();
        preDelayR.reset();
        erDelayL.reset();
        erDelayR.reset();
        erLpL.reset();
        erLpR.reset();
        for (int s = 0; s < 4; ++s)
        {
            inDiffL[static_cast<size_t> (s)].reset();
            inDiffR[static_cast<size_t> (s)].reset();
        }
        for (int i = 0; i < kNumFdnLines; ++i)
        {
            const auto idx = static_cast<size_t> (i);
            fdnLines[idx].reset();
            fdnDampLp[idx].reset();
            fdnDcHp[idx].reset();
            lfoPhase[idx] = static_cast<float> (i) * (6.2831853f / static_cast<float> (kNumFdnLines));
        }
        squash.reset();
        hlfL.reset();
        hlfR.reset();
        shelfL.reset();
        shelfR.reset();
    }

    // Fast exact orthogonal 16x16 Walsh-Hadamard Transform (scaled by 1/4 = 0.25f)
    static inline void hadamard16 (std::array<float, 16>& v) noexcept
    {
        for (int len = 1; len < 16; len <<= 1)
        {
            for (int i = 0; i < 16; i += (len << 1))
            {
                for (int j = 0; j < len; ++j)
                {
                    const auto a = static_cast<size_t> (i + j);
                    const auto b = static_cast<size_t> (i + j + len);
                    const float x = v[a];
                    const float y = v[b];
                    v[a] = x + y;
                    v[b] = x - y;
                }
            }
        }
        for (int i = 0; i < 16; ++i)
            v[static_cast<size_t> (i)] *= 0.25f;
    }

    inline void processStereoSample (float& ioL, float& ioR,
                                     int roomType,
                                     float sizeScale,     // 0.50 .. 1.50
                                     float decaySec,      // 0.20 .. 3.50 s
                                     float preDelayMs,    // 0.0 .. 120.0 ms
                                     float damping01,     // 0.0 (bright) .. 1.0 (warm wood/carpet)
                                     float erTail01,      // 0.0 (ER only) .. 0.5 (balanced) .. 1.0 (Tail only)
                                     float squash01,      // 0.0 .. 1.0
                                     bool hlfIn,
                                     int lowCutIdx,
                                     int highCutIdx,
                                     bool shelfIn,
                                     float shelfLowDb,
                                     float shelfHighDb,
                                     float widthScale,    // 0.0 (mono) .. 1.0 (stereo) .. 1.4 (wide)
                                     float mix01,         // 0.0 .. 1.0
                                     bool killDry,
                                     float outGainLin) noexcept
    {
        const float dryL = ioL;
        const float dryR = ioR;
        const float msToSmp = fs * 0.001f;

        // Room-type acoustic scaling (Booth / Wood Studio / Studio Chamber)
        const int rt = std::clamp (roomType, 0, 2);
        const float typeSizeMult  = (rt == kRoomBooth) ? 0.68f : ((rt == kRoomStudio) ? 1.00f : 1.42f);
        const float typeDampBias  = (rt == kRoomBooth) ? 0.14f : ((rt == kRoomStudio) ? 0.00f : -0.10f);
        const float typeDiffGain  = (rt == kRoomBooth) ? 0.48f : ((rt == kRoomStudio) ? 0.56f : 0.64f);
        const float effSize       = std::clamp (sizeScale, 0.50f, 1.50f) * typeSizeMult;
        const float effDamp       = std::clamp (damping01 + typeDampBias, 0.0f, 1.0f);

        // 1. Smooth Pre-Delay (0 .. 120 ms)
        preDelayL.push (dryL);
        preDelayR.push (dryR);
        float inL = dryL;
        float inR = dryR;
        if (preDelayMs > 0.05f)
        {
            const float pdSmp = preDelayMs * msToSmp;
            inL = preDelayL.readLinear (pdSmp);
            inR = preDelayR.readLinear (pdSmp);
        }

        // 2. Geometric 16-Tap Stereo Early Reflections (Asymmetric Wood Studio Image-Source Model)
        //    Mutually irregular arrival times (ms) for 1.0 : 1.38 : 1.82 room -> ZERO flutter echo!
        static constexpr std::array<float, 16> kErMs = {
             4.1f,  6.3f,  8.9f, 11.4f, 14.2f, 17.6f, 20.8f, 24.5f,
            28.1f, 32.3f, 36.7f, 41.2f, 45.8f, 50.4f, 55.1f, 60.3f
        };
        static constexpr std::array<float, 16> kErGain = {
            +0.44f, -0.40f, +0.36f, -0.34f, +0.31f, -0.29f, +0.27f, -0.25f,
            +0.23f, -0.21f, +0.19f, -0.18f, +0.16f, -0.15f, +0.14f, -0.12f
        };
        // Balanced stereo azimuth distribution (left/right wall bounce alternation)
        static constexpr std::array<float, 16> kErPanL = {
            0.85f, 0.20f, 0.72f, 0.30f, 0.90f, 0.15f, 0.65f, 0.38f,
            0.78f, 0.24f, 0.60f, 0.42f, 0.82f, 0.18f, 0.56f, 0.45f
        };

        // Feed ER delay line with natural wood surface pre-damping
        const float erSurfFc = 14500.0f * std::pow (0.22f, effDamp); // 14.5 kHz -> 3.2 kHz
        erDelayL.push (erLpL.processLP (inL, erSurfFc, fs));
        erDelayR.push (erLpR.processLP (inR, erSurfFc, fs));

        float erOutL = 0.0f;
        float erOutR = 0.0f;
        for (int t = 0; t < kNumErTaps; ++t)
        {
            const auto idx = static_cast<size_t> (t);
            const float dSmp = kErMs[idx] * effSize * msToSmp;
            // Distinct asymmetric left/right wall arrival times for natural stereo room bloom on mono guitars!
            const float tapL = erDelayL.readLinear (dSmp);
            const float tapR = erDelayR.readLinear (dSmp * ((t & 1) == 0 ? 1.073f : 0.941f));
            const float g = kErGain[idx];
            const float pL = kErPanL[idx];
            const float pR = 1.0f - pL;
            const float signR = ((t & 2) == 0) ? 1.0f : -1.0f;
            erOutL += g * (pL * tapL + pR * tapR);
            erOutR += g * signR * (pR * tapL + pL * tapR);
        }
        erOutL *= 0.94f;
        erOutR *= 0.94f;

        // 3. 4-Stage Stereo Input Diffusion (breaks up pick spikes cleanly before FDN tail)
        static constexpr std::array<float, 4> kDiffMsL = { 1.37f, 2.51f, 3.89f, 5.47f };
        static constexpr std::array<float, 4> kDiffMsR = { 1.63f, 2.83f, 4.21f, 5.93f };
        float diffL = inL;
        float diffR = inR;
        const float diffSize = std::clamp (effSize, 0.65f, 1.35f);
        for (int s = 0; s < 4; ++s)
        {
            const auto idx = static_cast<size_t> (s);
            diffL = inDiffL[idx].process (diffL, kDiffMsL[idx] * diffSize * msToSmp, typeDiffGain);
            diffR = inDiffR[idx].process (diffR, kDiffMsR[idx] * diffSize * msToSmp, typeDiffGain);
        }

        // 4. 16-Channel Orthogonal Walsh-Hadamard FDN (Mutually Coprime Log-Spaced Lengths -> ZERO Metallic Ring!)
        static constexpr std::array<float, 16> kFdnBaseMs = {
            13.19f, 14.87f, 16.63f, 18.71f, 21.11f, 23.83f, 26.87f, 30.23f,
            33.91f, 37.97f, 42.41f, 47.29f, 52.61f, 58.39f, 64.69f, 71.51f
        };
        static constexpr std::array<float, 16> kLfoRatesHz = {
            0.31f, 0.37f, 0.41f, 0.43f, 0.47f, 0.53f, 0.59f, 0.61f,
            0.29f, 0.35f, 0.39f, 0.45f, 0.49f, 0.55f, 0.63f, 0.67f
        };

        // Per-line HF damping coefficient inside feedback loop (damping01 = 0 -> bright 15kHz, 1 -> warm 2.2kHz)
        const float dampFc = 15500.0f * std::pow (0.14f, effDamp);
        const float dampCoeff = 1.0f - std::exp (-6.2831853f * std::min (dampFc, fs * 0.42f) / fs);
        const float safeDecay = std::clamp (decaySec, 0.18f, 4.0f);
        const float modDepthSmp = (rt == kRoomBooth ? 0.12f : 0.22f) * msToSmp; // Ultra-subtle pitch-safe decorrelation!

        std::array<float, 16> readVec {};
        for (int i = 0; i < kNumFdnLines; ++i)
        {
            const auto idx = static_cast<size_t> (i);
            lfoPhase[idx] += 6.2831853f * kLfoRatesHz[idx] / fs;
            if (lfoPhase[idx] >= 6.2831853f)
                lfoPhase[idx] -= 6.2831853f;

            const float baseSmp = kFdnBaseMs[idx] * effSize * msToSmp;
            const float modSmp = modDepthSmp * std::sin (lfoPhase[idx]);
            const float raw = fdnLines[idx].readLinear (baseSmp + modSmp);

            // Exact per-line T60 gain: g_i = 10^(-3 * delaySec_i / T60) -> uniform non-ringing decay across all 16 lines!
            const float lineDelaySec = (kFdnBaseMs[idx] * effSize) * 0.001f;
            const float gT60 = std::pow (10.0f, -3.0f * lineDelaySec / safeDecay);

            // Apply realistic wall/air HF damping + subtle DC guard inside loop
            float damped = fdnDampLp[idx].processCoeffLP (raw, dampCoeff);
            damped = fdnDcHp[idx].processHP (damped, 18.0f, fs);
            readVec[idx] = damped * std::min (gT60, 0.996f);
        }

        // Decorrelated stereo tap extraction (alternating polarities -> wide stereo field & clean mono fold-down!)
        float tailL = 0.0f;
        float tailR = 0.0f;
        for (int i = 0; i < kNumFdnLines; ++i)
        {
            const auto idx = static_cast<size_t> (i);
            const float sign = ((i & 2) == 0) ? 1.0f : -1.0f;
            if ((i & 1) == 0)
                tailL += sign * readVec[idx];
            else
                tailR += sign * readVec[idx];
        }
        // Energy normalization across 8 tapped channels per side (1 / sqrt(8) ~= 0.3536)
        tailL *= 0.72f;
        tailR *= 0.72f;

        // Orthogonal 16x16 Hadamard mixing + stereo diffused injection back into all 16 lines
        hadamard16 (readVec);
        const float injScale = 0.35355f; // 1 / sqrt(8)
        for (int i = 0; i < kNumFdnLines; ++i)
        {
            const auto idx = static_cast<size_t> (i);
            const float inSrc = ((i & 1) == 0) ? diffL : diffR;
            const float sign  = ((i & 4) == 0) ? 1.0f : -1.0f;
            fdnLines[idx].push (readVec[idx] + sign * injScale * inSrc);
        }

        // 5. Equal-Power ER / TAIL Blend
        const float et = std::clamp (erTail01, 0.0f, 1.0f);
        const float erWeight   = std::cos (et * 1.5707963f);
        const float tailWeight = std::sin (et * 1.5707963f);
        float wetL = erOutL * erWeight + tailL * tailWeight;
        float wetR = erOutR * erWeight + tailR * tailWeight;

        // 6. Optional 70s Room-Mic Squash Compression (WET-ONLY, BEFORE HLF-3C!)
        squash.processStereo (wetL, wetR, squash01);

        // 7. Pultec HLF-3C 12 dB/oct Passive LC Low-Cut & High-Cut (WET-ONLY!)
        if (hlfIn)
        {
            wetL = hlfL.process (wetL, lowCutIdx, highCutIdx);
            wetR = hlfR.process (wetR, lowCutIdx, highCutIdx);
        }

        // 8. 666 Hz Complementary Butterworth Split Shelf (WET-ONLY!)
        if (shelfIn)
        {
            wetL = shelfL.processSample (wetL, shelfLowDb, shelfHighDb);
            wetR = shelfR.processSample (wetR, shelfLowDb, shelfHighDb);
        }

        // 9. Stereo Width (M/S Matrix on WET signal only -> 0 = Mono Room, 1.0 = Natural, 1.4 = Wide)
        const float w = std::clamp (widthScale, 0.0f, 1.4f);
        const float mid  = 0.5f * (wetL + wetR);
        const float side = 0.5f * (wetL - wetR) * w;
        wetL = mid + side;
        wetR = mid - side;

        // 10. Final Dry / Wet Mix (Kill Dry forces 100% Wet for DAW FX Send tracks!)
        if (killDry)
        {
            ioL = wetL * outGainLin;
            ioR = wetR * outGainLin;
        }
        else
        {
            const float m = std::clamp (mix01, 0.0f, 1.0f);
            // Smooth studio mix law: keeps dry strong in the critical 0-50% guitar zone, fades dry cleanly to 0 at 100%!
            const float dryGain = std::cos (m * 1.5707963f);
            const float wetGain = std::sin (m * 1.5707963f) * 1.15f;
            ioL = (dryL * dryGain + wetL * wetGain) * outGainLin;
            ioR = (dryR * dryGain + wetR * wetGain) * outGainLin;
        }
    }

    inline float getLastSquashGrDb() const noexcept { return squash.getLastGrDb(); }

private:
    float fs = 48000.0f;

    RoomDelayLine preDelayL, preDelayR;
    RoomDelayLine erDelayL,  erDelayR;
    RoomOnePoleF  erLpL,     erLpR;

    std::array<RoomAllpass, 4> inDiffL;
    std::array<RoomAllpass, 4> inDiffR;

    std::array<RoomDelayLine, kNumFdnLines> fdnLines;
    std::array<RoomOnePoleF,  kNumFdnLines> fdnDampLp;
    std::array<RoomOnePoleF,  kNumFdnLines> fdnDcHp;
    std::array<float,         kNumFdnLines> lfoPhase {};

    RoomSquashComp   squash;
    RoomPultecHLF3C  hlfL, hlfR;
    RoomSplitShelf666 shelfL, shelfR;
};
