#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>

namespace groovedust
{

constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;

// Fast deterministic PRNG (Xorshift32) for real-time audio thread safety
struct FastRng
{
    uint32_t state = 0x12345678u;

    void seed(uint32_t s) noexcept { state = (s == 0u) ? 0x12345678u : s; }

    inline uint32_t nextU32() noexcept
    {
        uint32_t x = state;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state = x;
        return x;
    }

    // Returns [0.0f, 1.0f)
    inline float nextUniform() noexcept
    {
        return static_cast<float>(nextU32() >> 8) * (1.0f / 16777216.0f);
    }

    // Returns [-1.0f, 1.0f)
    inline float nextBipolar() noexcept
    {
        return nextUniform() * 2.0f - 1.0f;
    }
};

// Lightweight Direct Form II Transposed Biquad Filter
struct Biquad
{
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
    float a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    void reset() noexcept
    {
        z1 = 0.0f;
        z2 = 0.0f;
    }

    inline float process(float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void setLowPass(double sampleRate, double freq, double q = 0.7071) noexcept
    {
        freq = std::clamp(freq, 20.0, sampleRate * 0.45);
        const double w0 = kTwoPi * freq / sampleRate;
        const double cosW0 = std::cos(w0);
        const double alpha = std::sin(w0) / (2.0 * q);
        const double invA0 = 1.0 / (1.0 + alpha);

        b0 = static_cast<float>(((1.0 - cosW0) * 0.5) * invA0);
        b1 = static_cast<float>((1.0 - cosW0) * invA0);
        b2 = b0;
        a1 = static_cast<float>((-2.0 * cosW0) * invA0);
        a2 = static_cast<float>((1.0 - alpha) * invA0);
    }

    void setHighPass(double sampleRate, double freq, double q = 0.7071) noexcept
    {
        freq = std::clamp(freq, 15.0, sampleRate * 0.45);
        const double w0 = kTwoPi * freq / sampleRate;
        const double cosW0 = std::cos(w0);
        const double alpha = std::sin(w0) / (2.0 * q);
        const double invA0 = 1.0 / (1.0 + alpha);

        b0 = static_cast<float>(((1.0 + cosW0) * 0.5) * invA0);
        b1 = static_cast<float>(-(1.0 + cosW0) * invA0);
        b2 = b0;
        a1 = static_cast<float>((-2.0 * cosW0) * invA0);
        a2 = static_cast<float>((1.0 - alpha) * invA0);
    }

    void setBandPass(double sampleRate, double freq, double q = 1.0) noexcept
    {
        freq = std::clamp(freq, 30.0, sampleRate * 0.45);
        const double w0 = kTwoPi * freq / sampleRate;
        const double cosW0 = std::cos(w0);
        const double alpha = std::sin(w0) / (2.0 * q);
        const double invA0 = 1.0 / (1.0 + alpha);

        b0 = static_cast<float>(alpha * invA0);
        b1 = 0.0f;
        b2 = -b0;
        a1 = static_cast<float>((-2.0 * cosW0) * invA0);
        a2 = static_cast<float>((1.0 - alpha) * invA0);
    }

    void setPeaking(double sampleRate, double freq, double q, double gainDb) noexcept
    {
        freq = std::clamp(freq, 20.0, sampleRate * 0.45);
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = kTwoPi * freq / sampleRate;
        const double cosW0 = std::cos(w0);
        const double alpha = std::sin(w0) / (2.0 * q);
        const double invA0 = 1.0 / (1.0 + alpha / A);

        b0 = static_cast<float>((1.0 + alpha * A) * invA0);
        b1 = static_cast<float>((-2.0 * cosW0) * invA0);
        b2 = static_cast<float>((1.0 - alpha * A) * invA0);
        a1 = b1;
        a2 = static_cast<float>((1.0 - alpha / A) * invA0);
    }

    void setHighShelf(double sampleRate, double freq, double q, double gainDb) noexcept
    {
        freq = std::clamp(freq, 40.0, sampleRate * 0.45);
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = kTwoPi * freq / sampleRate;
        const double cosW0 = std::cos(w0);
        const double alpha = std::sin(w0) / (2.0 * q);
        const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;
        const double invA0 = 1.0 / ((A + 1.0) - (A - 1.0) * cosW0 + twoSqrtAAlpha);

        b0 = static_cast<float>((A * ((A + 1.0) + (A - 1.0) * cosW0 + twoSqrtAAlpha)) * invA0);
        b1 = static_cast<float>((-2.0 * A * ((A - 1.0) + (A + 1.0) * cosW0)) * invA0);
        b2 = static_cast<float>((A * ((A + 1.0) + (A - 1.0) * cosW0 - twoSqrtAAlpha)) * invA0);
        a1 = static_cast<float>((2.0 * ((A - 1.0) - (A + 1.0) * cosW0)) * invA0);
        a2 = static_cast<float>(((A + 1.0) - (A - 1.0) * cosW0 - twoSqrtAAlpha) * invA0);
    }

    void setLowShelf(double sampleRate, double freq, double q, double gainDb) noexcept
    {
        freq = std::clamp(freq, 20.0, sampleRate * 0.45);
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = kTwoPi * freq / sampleRate;
        const double cosW0 = std::cos(w0);
        const double alpha = std::sin(w0) / (2.0 * q);
        const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;
        const double invA0 = 1.0 / ((A + 1.0) + (A - 1.0) * cosW0 + twoSqrtAAlpha);

        b0 = static_cast<float>((A * ((A + 1.0) - (A - 1.0) * cosW0 + twoSqrtAAlpha)) * invA0);
        b1 = static_cast<float>((2.0 * A * ((A - 1.0) - (A + 1.0) * cosW0)) * invA0);
        b2 = static_cast<float>((A * ((A + 1.0) - (A - 1.0) * cosW0 - twoSqrtAAlpha)) * invA0);
        a1 = static_cast<float>((-2.0 * ((A - 1.0) + (A + 1.0) * cosW0)) * invA0);
        a2 = static_cast<float>(((A + 1.0) + (A - 1.0) * cosW0 - twoSqrtAAlpha) * invA0);
    }

    // Exact complex frequency response H(e^{j w}) used by both verification and UI graph
    std::complex<double> evalResponse(double sampleRate, double freq) const noexcept
    {
        const double safeSr = (sampleRate > 1.0) ? sampleRate : 44100.0;
        const double w = kTwoPi * std::clamp(freq, 1.0, safeSr * 0.499) / safeSr;
        const std::complex<double> zInv1(std::cos(w), -std::sin(w));
        const std::complex<double> zInv2(std::cos(2.0 * w), -std::sin(2.0 * w));

        const std::complex<double> num = static_cast<double>(b0)
                                       + static_cast<double>(b1) * zInv1
                                       + static_cast<double>(b2) * zInv2;
        const std::complex<double> den = 1.0
                                       + static_cast<double>(a1) * zInv1
                                       + static_cast<double>(a2) * zInv2;
        return num / den;
    }
};

// Simple 1-pole DC blocker for asymmetric analog saturation stages
struct DcBlocker
{
    float prevX = 0.0f;
    float prevY = 0.0f;

    void reset() noexcept
    {
        prevX = 0.0f;
        prevY = 0.0f;
    }

    inline float process(float x, float pole = 0.995f) noexcept
    {
        const float y = x - prevX + pole * prevY;
        prevX = x;
        prevY = y;
        return y;
    }
};

struct EraPreset
{
    float loCutHz;
    double loCutQ;
    float hiCutHz;
    double hiCutQ;
    int slopeIndex;      // 0 = 12 dB/oct resonant 2nd-order filter
    float filterMixPct;  // 100% wet (pure linear IIR filter)
    float makeupDb;
};

inline constexpr std::array<EraPreset, 6> kEraPresets = {{
    // Vintage phonograph & vinyl playback resonant era curves (1930 - 2000)
    { 818.0f, 1.58,  3937.0f, 1.41, 0, 100.0f, 0.65f }, // 1930
    { 605.0f, 1.24,  7071.0f, 0.98, 0, 100.0f, 0.41f }, // 1950
    { 356.0f, 0.96,  8909.0f, 0.70, 0, 100.0f, 0.32f }, // 1960
    { 150.0f, 0.98, 12873.0f, 0.61, 0, 100.0f, 0.14f }, // 1970
    {  79.0f, 0.69, 15504.0f, 0.39, 0, 100.0f, 0.03f }, // 1980
    {  20.0f, 0.70, 16596.0f, 0.32, 0, 100.0f, 0.00f }  // 2000
}};

struct VinylParams
{
    float mech = 0.0f;       // 0..1
    float wear = 0.0f;       // 0..1
    float elec = 0.0f;       // 0..1
    float dust = 0.0f;       // 0..1
    float scratch = 0.0f;    // 0..1
    float warpDepth = 0.0f;  // 0..1
    int warpModel = 0;       // 0..3
    int yearIndex = 5;       // 0:1930, 1:1950, 2:1960, 3:1970, 4:1980, 5:2000
    int rpmIndex = 0;        // 0:33, 1:45, 2:78
    int humIndex = 1;        // 0:50Hz, 1:60Hz
    float loCutHz = 20.0f;   // 20..2000 Hz
    float hiCutHz = 20000.0f;// 800..20000 Hz
    int filterSlope = 0;     // 0:12 dB/oct, 1:24 dB/oct
    float filterMix = 1.0f;  // 0..1
    bool glue = false;       // Vintage optical glue compressor
    bool lofi = false;
    bool mono = false;
    bool spinDown = false;
    float inputGainDb = 0.0f;
    float outputGainDb = 0.0f;
};

class VinylEngine
{
public:
    void prepare(double sampleRate, int numChannels)
    {
        sr = (sampleRate > 8000.0) ? sampleRate : 44100.0;
        channels = std::max(1, std::min(numChannels, 2));

        // Allocate warp delay buffer (120 ms safety headroom)
        warpBufSize = std::max(256, static_cast<int>(sr * 0.12));
        for (int c = 0; c < 2; ++c)
        {
            warpBuffer[c].assign(static_cast<size_t>(warpBufSize), 0.0f);
            warpWritePos[c] = 0;
        }

        // Allocate spin-down circular buffer (8 seconds for lush ~4.0s heavy-platter brake + spin-up)
        spinBufSize = std::max(4096, static_cast<int>(sr * 8.0));
        for (int c = 0; c < 2; ++c)
            spinBuffer[c].assign(static_cast<size_t>(spinBufSize), 0.0f);

        spinWritePos = 0;
        spinReadPos = 0.0;
        spinSpeed = 1.0;
        spinProgress = 0.0;
        spinUpStartSpeed = 1.0;
        spinUpProgress = 1.0;
        spinMix = 0.0f;

        // Seed RNGs differently per channel for natural stereo crackle
        rng[0].seed(0xA341316Cu);
        rng[1].seed(0xC8013EA4u);
        sharedRng.seed(0x5F3759DFu);

        // Configure fixed artifact shaping filters
        for (int c = 0; c < 2; ++c)
        {
            mechRumbleFilter[c].setBandPass(sr, 65.0, 0.8);
            mechWhirFilter[c].setBandPass(sr, 140.0, 1.8);
            dustSharpFilter[c].setBandPass(sr, 5400.0, 1.8);
            dustWarmFilter[c].setBandPass(sr, 1900.0, 1.5);
            dustAirHpf[c].setHighPass(sr, 1800.0, 0.7071);
            scratchThumpFilter[c].setBandPass(sr, 240.0, 1.1);
            scratchTickFilter[c].setBandPass(sr, 3600.0, 1.6);
            elecHissHpf[c].setHighPass(sr, 1500.0, 0.7071);
            elecHissLpf[c].setLowPass(sr, 9000.0, 0.7071);
            lofiAntiAlias[c].setLowPass(sr, 6500.0, 0.7071);
        }

        // Precompute DC blocker pole scaled to sample rate (~12 Hz corner)
        dcPole = static_cast<float>(std::exp(-kTwoPi * 12.0 / sr));

        // Precompute optical glue envelope coefficients
        glueAttackCoeff = static_cast<float>(1.0 - std::exp(-1.0 / (0.012 * sr)));
        glueReleaseCoeff = static_cast<float>(1.0 - std::exp(-1.0 / (0.140 * sr)));

        // Scratch impulse decay (~1.2 ms time constant)
        scratchDecay = static_cast<float>(std::exp(-1.0 / (0.0012 * sr)));

        // Force initial filter update
        lastYearIndex = -1;
        lastWearCutoff = -1.0;
        lastLoCutHz = -1.0f;
        lastHiCutHz = -1.0f;

        smLogLoCut = std::log(kEraPresets[0].loCutHz);
        smLogHiCut = std::log(kEraPresets[0].hiCutHz);
        smWear = 0.10f;
        updateEraContour(0);
        updateLoCutFilters(kEraPresets[0].loCutHz);
        updateHiCutFilters(kEraPresets[0].hiCutHz);
        updateWearFilters(0.10f);

        reset();
    }

    void reset() noexcept
    {
        for (int c = 0; c < 2; ++c)
        {
            std::fill(warpBuffer[c].begin(), warpBuffer[c].end(), 0.0f);
            std::fill(spinBuffer[c].begin(), spinBuffer[c].end(), 0.0f);
            warpWritePos[c] = 0;

            loCut1[c].reset();
            loCut2[c].reset();
            hiCut1[c].reset();
            hiCut2[c].reset();
            wearHpf[c].reset();
            wearLpf[c].reset();
            wearLpf2[c].reset();
            dustToneLpf[c].reset();

            mechRumbleFilter[c].reset();
            mechWhirFilter[c].reset();
            dustSharpFilter[c].reset();
            dustWarmFilter[c].reset();
            dustAirHpf[c].reset();
            scratchThumpFilter[c].reset();
            scratchTickFilter[c].reset();
            elecHissHpf[c].reset();
            elecHissLpf[c].reset();
            lofiAntiAlias[c].reset();

            eraDc[c].reset();
            wearDc[c].reset();

            pinkB0[c] = pinkB1[c] = pinkB2[c] = 0.0f;
            dustPinkB0[c] = dustPinkB1[c] = dustPinkB2[c] = 0.0f;
            lofiHeld[c] = 0.0f;
            lofiCounter[c] = 0;
        }

        spinWritePos = 0;
        spinReadPos = 0.0;
        spinSpeed = 1.0;
        spinProgress = 0.0;
        spinUpStartSpeed = 1.0;
        spinUpProgress = 1.0;
        spinMix = 0.0f;
        wasSpinDown = false;

        rpmPhase = 0.0;
        humPhase = 0.0;
        driftValue = 0.0f;
        driftTarget = 0.0f;
        scratchEnv = 0.0f;
        scratchTriggerPhase = 0.27;
        scratchTriggeredThisRev = false;

        smoothedWarpDelay = 2.0;
        currentWarpLfo = 0.0;
        glueEnv = 0.0f;
        filterUpdateCounter = 0;

        lastPeakL = 0.0f;
        lastPeakR = 0.0f;
    }

    double getCurrentPlatterSpeed() const noexcept { return spinSpeed; }
    double getCurrentWarpOffset() const noexcept { return currentWarpLfo; }
    float getLastBlockPeakL() const noexcept { return lastPeakL; }
    float getLastBlockPeakR() const noexcept { return lastPeakR; }

    void processBlock(float* const* channelData, int numChannels, int numSamples, const VinylParams& p) noexcept
    {
        const int activeCh = std::min(numChannels, 2);
        if (activeCh <= 0 || numSamples <= 0)
            return;

        const int clampedYear = std::clamp(p.yearIndex, 0, 5);
        if (clampedYear != lastYearIndex)
            updateEraContour(clampedYear);

        const auto& era = kEraPresets[static_cast<size_t>(clampedYear)];
        const float eraMakeupGain = std::pow(10.0f, era.makeupDb / 20.0f);

        const float targetInGain = std::pow(10.0f, p.inputGainDb / 20.0f);
        const float targetOutGain = std::pow(10.0f, p.outputGainDb / 20.0f);
        const float targetLogLoCut = std::log(std::clamp(p.loCutHz, 20.0f, 2000.0f));
        const float targetLogHiCut = std::log(std::clamp(p.hiCutHz, 800.0f, 20000.0f));
        const float targetFilterMix = std::clamp(p.filterMix, 0.0f, 1.0f);
        const float targetGlue = p.glue ? 1.0f : 0.0f;
        const bool slope24 = (p.filterSlope == 1);

        const double baseRpmHz = (p.rpmIndex == 0) ? (33.3333 / 60.0)
                               : (p.rpmIndex == 1) ? (45.0 / 60.0)
                                                   : (78.0 / 60.0);
        const double humHz = (p.humIndex == 0) ? 50.0 : 60.0;
        const double humInc = kTwoPi * humHz / sr;

        // Warmer vintage Lo-Fi downsample step (~14.7 kHz effective)
        const int lofiStep = std::max(1, static_cast<int>(std::round(sr / 14700.0)));

        // Smooth coefficient for parameter changes (~15 ms)
        const float smoothCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(0.015 * sr));
        // Smooth coefficient for warp delay line time (~10 ms) so model switches never click
        const double delaySmoothCoeff = 1.0 - std::exp(-1.0 / (0.010 * sr));

        // Spin-down heavy-platter brake (~4.0s deceleration) & smooth motor spin-up (~0.55s + cosine crossfade)
        const double spinDownInc = 1.0 / (4.0 * sr);
        const double spinUpBaseInc = 1.0 / (0.55 * sr);

        // Dust impulse probability per sample (power-law amplitude produces natural dense micro-crackle)
        const float dustProb = (p.dust * p.dust) * static_cast<float>(34.0 / sr);

        // Max warp modulation swing (~8 ms peak-to-peak, musical wow/flutter)
        const double maxSwingSamples = 0.008 * sr;

        // Vintage glue constants (-16 dBFS threshold, 2.5:1 ratio, 6 dB soft knee, +2 dB makeup)
        constexpr float glueThreshDb = -16.0f;
        constexpr float glueRatio = 2.5f;
        constexpr float glueKneeDb = 6.0f;
        constexpr float glueSlope = 1.0f - (1.0f / glueRatio);
        const float glueMakeupLin = std::pow(10.0f, 2.0f / 20.0f);

        float blockPeakL = 0.0f;
        float blockPeakR = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            // Smooth continuous parameters
            smInGain += smoothCoeff * (targetInGain - smInGain);
            smOutGain += smoothCoeff * (targetOutGain - smOutGain);
            smMech += smoothCoeff * (std::clamp(p.mech, 0.0f, 1.0f) - smMech);
            smWear += smoothCoeff * (std::clamp(p.wear, 0.0f, 1.0f) - smWear);
            smElec += smoothCoeff * (std::clamp(p.elec, 0.0f, 1.0f) - smElec);
            smDust += smoothCoeff * (std::clamp(p.dust, 0.0f, 1.0f) - smDust);
            smScratch += smoothCoeff * (std::clamp(p.scratch, 0.0f, 1.0f) - smScratch);
            smWarp += smoothCoeff * (std::clamp(p.warpDepth, 0.0f, 1.0f) - smWarp);
            smFilterMix += smoothCoeff * (targetFilterMix - smFilterMix);
            smLogLoCut += smoothCoeff * (targetLogLoCut - smLogLoCut);
            smLogHiCut += smoothCoeff * (targetLogHiCut - smLogHiCut);
            smGlue += smoothCoeff * (targetGlue - smGlue);

            // Refresh smoothed filter coefficients every 16 samples when changed
            if ((filterUpdateCounter & 15) == 0)
            {
                const float loHz = std::exp(smLogLoCut);
                const float hiHz = std::exp(smLogHiCut);
                if (std::abs(std::log(loHz / std::max(1.0f, lastLoCutHz))) > 1.0e-4f)
                    updateLoCutFilters(loHz);
                if (std::abs(std::log(hiHz / std::max(1.0f, lastHiCutHz))) > 1.0e-4f)
                    updateHiCutFilters(hiHz);

                const double wearCutoff = 19500.0 * std::pow(2100.0 / 19500.0, static_cast<double>(smWear));
                if (std::abs(wearCutoff - lastWearCutoff) > 0.5)
                    updateWearFilters(smWear);
            }
            ++filterUpdateCounter;

            // 1. Update Spin Down (~4.0s brake) & Smooth Motor Spin-Up (no hard cut!)
            if (p.spinDown)
            {
                if (!wasSpinDown)
                {
                    // Lock to live stream when starting from normal playback
                    if (spinMix < 0.05f)
                    {
                        spinReadPos = static_cast<double>(spinWritePos);
                        spinProgress = 0.0;
                        spinSpeed = 1.0;
                    }
                    else
                    {
                        // Re-engaging mid spin-up: continue braking smoothly from current speed
                        spinProgress = 1.0 - std::pow(std::clamp(spinSpeed, 0.0, 1.0), 1.0 / 1.35);
                    }
                    spinMix = 1.0f;
                    wasSpinDown = true;
                }
                spinProgress = std::min(1.0, spinProgress + spinDownInc);
                spinSpeed = (spinProgress >= 1.0) ? 0.0 : std::pow(1.0 - spinProgress, 1.35);
                if (spinSpeed < 0.0005)
                    spinSpeed = 0.0;
            }
            else
            {
                if (wasSpinDown)
                {
                    wasSpinDown = false;
                    spinUpStartSpeed = spinSpeed;
                    spinUpProgress = 0.0;
                    // If platter had fully stopped (silent), re-anchor to live audio so motor pitches up fresh audio
                    if (spinSpeed <= 0.001)
                        spinReadPos = static_cast<double>(spinWritePos);
                }

                if (spinUpProgress < 1.0)
                {
                    // Shorter spin-up if released early, full ~0.55s motor spin-up from dead stop
                    const double speedGap = std::max(0.25, 1.0 - spinUpStartSpeed);
                    spinUpProgress = std::min(1.0, spinUpProgress + (spinUpBaseInc / speedGap));

                    // High-torque turntable motor ease-out acceleration: 1 - (1 - t)^2
                    const double eased = 1.0 - (1.0 - spinUpProgress) * (1.0 - spinUpProgress);
                    spinSpeed = spinUpStartSpeed + (1.0 - spinUpStartSpeed) * eased;

                    // First 50% pure motor pitch-up, final 50% (~220-275ms) silky cosine crossfade into live stream
                    if (spinUpProgress <= 0.50)
                    {
                        spinMix = 1.0f;
                    }
                    else
                    {
                        const double fadeT = (spinUpProgress - 0.50) / 0.50;
                        spinMix = static_cast<float>(0.5 * (1.0 + std::cos(kPi * fadeT)));
                    }

                    if (spinUpProgress >= 1.0)
                    {
                        spinSpeed = 1.0;
                        spinMix = 0.0f;
                    }
                }
                else
                {
                    spinSpeed = 1.0;
                    spinMix = 0.0f;
                }
            }

            // Advance platter phase scaled by current platter speed
            rpmPhase += (baseRpmHz * spinSpeed) / sr;
            bool revolutionWrapped = false;
            if (rpmPhase >= 1.0)
            {
                rpmPhase -= 1.0;
                revolutionWrapped = true;
                scratchTriggeredThisRev = false;
                // Subtle jitter around nominal groove angle so scratch feels organic
                scratchTriggerPhase = 0.25 + 0.06 * static_cast<double>(sharedRng.nextBipolar());
            }

            // Advance mains hum phase (independent of platter spin)
            humPhase += humInc;
            if (humPhase >= kTwoPi)
                humPhase -= kTwoPi;

            // Slow random drift for Warp Model 3
            if (revolutionWrapped)
                driftTarget = sharedRng.nextBipolar();
            driftValue += 0.00015f * (driftTarget - driftValue);

            // Single-spot physical hairline scratch trigger per revolution
            float scratchPulse = 0.0f;
            if (smScratch > 0.001f)
            {
                if (!scratchTriggeredThisRev && rpmPhase >= scratchTriggerPhase)
                {
                    scratchTriggeredThisRev = true;
                    if (sharedRng.nextUniform() < (0.45f + 0.55f * smScratch))
                        scratchEnv = 0.45f + 0.55f * sharedRng.nextUniform();
                }
                if (scratchEnv > 0.0001f)
                {
                    // Sharp initial impulse with crisp broadband noise tail
                    scratchPulse = scratchEnv * (0.45f + 0.55f * sharedRng.nextBipolar());
                    scratchEnv *= scratchDecay;
                }
            }

            // 2. Compute SINGLE mono Warp LFO (zero L/R phase offset => zero stereo panning!)
            const double theta = rpmPhase * kTwoPi;
            double warpLfo = 0.0;
            switch (p.warpModel)
            {
                case 0: // Classic Sine (pure wow)
                    warpLfo = std::sin(theta);
                    break;
                case 1: // Asymmetric Pressed Disc
                    warpLfo = 0.65 * std::sin(theta) + 0.35 * std::sin(2.0 * theta + 0.6);
                    break;
                case 2: // Worn Spindle (Wow + Flutter)
                    warpLfo = 0.70 * std::sin(theta) + 0.20 * std::sin(3.0 * theta) + 0.10 * std::sin(5.0 * theta);
                    break;
                default: // Organic Drift
                    warpLfo = 0.70 * std::sin(theta) + 0.30 * static_cast<double>(driftValue);
                    break;
            }
            warpLfo = std::clamp(warpLfo, -1.0, 1.0);
            currentWarpLfo = warpLfo * static_cast<double>(smWarp);

            const double warpScale = static_cast<double>(smWarp * smWarp);
            const double targetDelay = 2.0 + (0.5 + 0.5 * warpLfo) * warpScale * maxSwingSamples;
            smoothedWarpDelay += delaySmoothCoeff * (targetDelay - smoothedWarpDelay);

            // AC ground-loop harmonics (fundamental + 2nd + 3rd + 5th)
            const float humSample = static_cast<float>(
                0.55 * std::sin(humPhase) +
                0.22 * std::sin(2.0 * humPhase) +
                0.15 * std::sin(3.0 * humPhase) +
                0.08 * std::sin(5.0 * humPhase));

            const bool bypassHp = (lastLoCutHz <= 20.5f);
            const bool bypassLp = (lastHiCutHz >= 19800.0f);
            const float spinF = static_cast<float>(spinSpeed);
            const float grooveMod = 0.85f + 0.15f * static_cast<float>(std::sin(theta));

            float frame[2] = { 0.0f, 0.0f };

            for (int c = 0; c < activeCh; ++c)
            {
                float x = channelData[c][i] * smInGain;

                // Write to spin-down ring buffer
                spinBuffer[c][static_cast<size_t>(spinWritePos)] = x;

                // Blend spun buffer smoothly (1.0 during brake & early spin-up, cosine crossfade into live stream)
                if (spinMix > 0.0001f)
                {
                    const float speedAmp = static_cast<float>(std::clamp(spinSpeed * 8.0, 0.0, 1.0));
                    const float spun = readCubic(spinBuffer[c], spinBufSize, spinReadPos) * speedAmp;
                    x = x * (1.0f - spinMix) + spun * spinMix;
                }

                // A. Stereo-locked Warp fractional delay line (always read smoothly, zero jump)
                auto& wBuf = warpBuffer[c];
                wBuf[static_cast<size_t>(warpWritePos[c])] = x;
                double readIdx = static_cast<double>(warpWritePos[c]) - smoothedWarpDelay;
                while (readIdx < 0.0)
                    readIdx += static_cast<double>(warpBufSize);
                x = readCubic(wBuf, warpBufSize, readIdx);
                warpWritePos[c] = (warpWritePos[c] + 1) % warpBufSize;

                // B. Wear: worn-groove HPF + 24 dB/oct LPF + subtle stylus warmth
                if (smWear > 0.001f)
                {
                    const float drive = 1.0f + smWear * 1.8f;
                    const float bias = 0.06f * smWear;
                    const float sat = std::tanh((x + bias) * drive) / drive;
                    const float warmed = wearDc[c].process(sat, dcPole);
                    x = x * (1.0f - smWear * 0.55f) + warmed * (smWear * 0.55f);
                    x = wearHpf[c].process(x);
                    x = wearLpf[c].process(x);
                    x = wearLpf2[c].process(x);
                }

                // C. Era & User Filter Stage (resonant HPF + LPF)
                const float dry = x;
                float wet = x;

                if (!bypassHp)
                {
                    wet = loCut1[c].process(wet);
                    if (slope24)
                        wet = loCut2[c].process(wet);
                }

                if (!bypassLp)
                {
                    wet = hiCut1[c].process(wet);
                    if (slope24)
                        wet = hiCut2[c].process(wet);
                }

                wet *= eraMakeupGain;
                x = dry * (1.0f - smFilterMix) + wet * smFilterMix;

                // D. Lo-Fi Mode (vintage 12-bit / ~14.7 kHz sample-and-hold + warm LPF)
                if (p.lofi)
                {
                    if (lofiCounter[c] == 0)
                    {
                        constexpr float levels = 2048.0f; // ~12-bit signed
                        lofiHeld[c] = std::round(x * levels) / levels;
                    }
                    lofiCounter[c] = (lofiCounter[c] + 1) % lofiStep;
                    x = lofiAntiAlias[c].process(lofiHeld[c]);
                }

                // E. Post-Filter Mechanical Noise (survives 1930's 380 Hz HPF!)
                if (smMech > 0.001f)
                {
                    const float white = rng[c].nextBipolar();
                    pinkB0[c] = 0.99765f * pinkB0[c] + white * 0.0990460f;
                    pinkB1[c] = 0.96300f * pinkB1[c] + white * 0.2965164f;
                    pinkB2[c] = 0.57000f * pinkB2[c] + white * 1.0526913f;
                    const float pink = (pinkB0[c] + pinkB1[c] + pinkB2[c] + white * 0.1848f) * 0.16f;
                    const float rumble = mechRumbleFilter[c].process(pink) * grooveMod;
                    const float whir = mechWhirFilter[c].process(pink) * 0.35f;
                    x += (rumble + whir) * smMech * 0.42f * spinF;
                }

                // F. Post-Filter Electrical Noise (50/60 Hz hum + filtered preamp hiss)
                if (smElec > 0.001f)
                {
                    const float rawHiss = rng[c].nextBipolar();
                    const float hiss = elecHissLpf[c].process(elecHissHpf[c].process(rawHiss));
                    x += (humSample * 0.038f + hiss * 0.011f) * smElec;
                }

                // G. Post-Filter Dust (continuous groove micro-air + dual-band power-law crackle)
                if (smDust > 0.001f)
                {
                    // Layer A: subtle continuous groove floor air
                    const float wAir = rng[c].nextBipolar();
                    dustPinkB0[c] = 0.99765f * dustPinkB0[c] + wAir * 0.0990460f;
                    dustPinkB1[c] = 0.96300f * dustPinkB1[c] + wAir * 0.2965164f;
                    dustPinkB2[c] = 0.57000f * dustPinkB2[c] + wAir * 1.0526913f;
                    const float dustPink = (dustPinkB0[c] + dustPinkB1[c] + dustPinkB2[c] + wAir * 0.1848f) * 0.12f;
                    const float grooveAir = dustAirHpf[c].process(dustPink) * 0.045f * grooveMod;

                    // Layer B: power-law random micro-crackles & occasional pops
                    float sharpImp = 0.0f;
                    float warmImp = 0.0f;
                    if (rng[c].nextUniform() < dustProb)
                    {
                        const float u = rng[c].nextUniform();
                        // Power-law emphasizes many tiny natural ticks with fewer loud pops
                        const float amp = (0.08f + 0.92f * (u * u * u));
                        const float signedAmp = (rng[c].nextUniform() > 0.5f) ? amp : -amp;
                        if (rng[c].nextUniform() < 0.62f)
                            sharpImp = signedAmp;
                        else
                            warmImp = signedAmp * 0.85f;
                    }

                    const float crackle = dustSharpFilter[c].process(sharpImp) * 0.90f
                                        + dustWarmFilter[c].process(warmImp) * 0.65f;
                    const float dustSum = dustToneLpf[c].process(grooveAir + crackle);
                    x += dustSum * smDust * 0.72f * spinF;
                }

                // H. Post-Filter Scratch (tight physical needle click + low stylus bump)
                if (smScratch > 0.001f)
                {
                    const float thump = scratchThumpFilter[c].process(scratchPulse);
                    const float tick = scratchTickFilter[c].process(scratchPulse);
                    x += (thump * 0.60f + tick * 0.75f) * smScratch * 0.85f;
                }

                frame[c] = x;
            }

            // Advance spin-down pointers once per sample frame
            spinWritePos = (spinWritePos + 1) % spinBufSize;
            if (spinMix > 0.0001f)
            {
                spinReadPos += spinSpeed;
                while (spinReadPos >= static_cast<double>(spinBufSize))
                    spinReadPos -= static_cast<double>(spinBufSize);
            }
            else
            {
                spinReadPos = static_cast<double>(spinWritePos);
            }

            // I. Vintage Optical Glue Compressor (stereo-linked, soft-knee, click-free crossfade)
            if (smGlue > 0.001f)
            {
                const float peak = (activeCh == 2)
                                 ? std::max(std::abs(frame[0]), std::abs(frame[1]))
                                 : std::abs(frame[0]);
                const float envCoeff = (peak > glueEnv) ? glueAttackCoeff : glueReleaseCoeff;
                glueEnv += envCoeff * (peak - glueEnv);

                const float envDb = 20.0f * std::log10(std::max(glueEnv, 1.0e-6f));
                const float diff = envDb - glueThreshDb;
                float gainRedDb = 0.0f;
                if (diff > -glueKneeDb * 0.5f)
                {
                    if (diff < glueKneeDb * 0.5f)
                    {
                        const float xk = diff + glueKneeDb * 0.5f;
                        gainRedDb = -glueSlope * (xk * xk) / (2.0f * glueKneeDb);
                    }
                    else
                    {
                        gainRedDb = -glueSlope * diff;
                    }
                }
                const float compGain = std::pow(10.0f, gainRedDb / 20.0f) * glueMakeupLin;
                for (int c = 0; c < activeCh; ++c)
                {
                    const float comped = frame[c] * compGain;
                    frame[c] = frame[c] * (1.0f - smGlue) + comped * smGlue;
                }
            }
            else
            {
                glueEnv *= 0.999f;
            }

            // J. Stereo / Mono sum
            if (p.mono && activeCh == 2)
            {
                const float mid = 0.5f * (frame[0] + frame[1]);
                frame[0] = mid;
                frame[1] = mid;
            }

            // K. Output Gain + continuous piecewise soft ceiling (no jump discontinuity!)
            for (int c = 0; c < activeCh; ++c)
            {
                float out = frame[c] * smOutGain;
                const float mag = std::abs(out);
                if (mag > 0.90f)
                {
                    const float sign = (out >= 0.0f) ? 1.0f : -1.0f;
                    out = sign * (0.90f + 0.10f * std::tanh((mag - 0.90f) / 0.10f));
                }
                channelData[c][i] = out;

                if (c == 0)
                    blockPeakL = std::max(blockPeakL, std::abs(out));
                else
                    blockPeakR = std::max(blockPeakR, std::abs(out));
            }
        }

        lastPeakL = blockPeakL;
        lastPeakR = (activeCh == 2) ? blockPeakR : blockPeakL;
    }

private:
    static inline float readCubic(const std::vector<float>& buf, int size, double pos) noexcept
    {
        int i1 = static_cast<int>(pos) % size;
        if (i1 < 0)
            i1 += size;
        const int i0 = (i1 - 1 + size) % size;
        const int i2 = (i1 + 1) % size;
        const int i3 = (i1 + 2) % size;
        const float frac = static_cast<float>(pos - std::floor(pos));

        const float y0 = buf[static_cast<size_t>(i0)];
        const float y1 = buf[static_cast<size_t>(i1)];
        const float y2 = buf[static_cast<size_t>(i2)];
        const float y3 = buf[static_cast<size_t>(i3)];

        const float a0 = -0.5f * y0 + 1.5f * y1 - 1.5f * y2 + 0.5f * y3;
        const float a1 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float a2 = -0.5f * y0 + 0.5f * y2;
        const float a3 = y1;

        return ((a0 * frac + a1) * frac + a2) * frac + a3;
    }

    void updateEraContour(int yearIdx) noexcept
    {
        lastYearIndex = yearIdx;
        const auto& era = kEraPresets[static_cast<size_t>(std::clamp(yearIdx, 0, 5))];
        currentLoCutQ = era.loCutQ;
        currentHiCutQ = era.hiCutQ;
        // Track era softly for dust tone filtering (1930 ~5.5 kHz .. 2000 ~16 kHz)
        static constexpr std::array<double, 6> kDustToneHz = {
            5500.0, 7400.0, 9600.0, 12000.0, 14200.0, 16000.0
        };
        const double dustHz = kDustToneHz[static_cast<size_t>(std::clamp(yearIdx, 0, 5))];
        for (int ch = 0; ch < 2; ++ch)
            dustToneLpf[ch].setLowPass(sr, dustHz, 0.7071);

        if (lastLoCutHz > 0.0f)
            updateLoCutFilters(lastLoCutHz);
        if (lastHiCutHz > 0.0f)
            updateHiCutFilters(lastHiCutHz);
    }

    void updateLoCutFilters(float hz) noexcept
    {
        lastLoCutHz = std::clamp(hz, 20.0f, 2000.0f);
        for (int ch = 0; ch < 2; ++ch)
        {
            loCut1[ch].setHighPass(sr, static_cast<double>(lastLoCutHz), currentLoCutQ);
            loCut2[ch].setHighPass(sr, static_cast<double>(lastLoCutHz), 0.7071);
        }
    }

    void updateHiCutFilters(float hz) noexcept
    {
        lastHiCutHz = std::clamp(hz, 800.0f, 20000.0f);
        for (int ch = 0; ch < 2; ++ch)
        {
            hiCut1[ch].setLowPass(sr, static_cast<double>(lastHiCutHz), currentHiCutQ);
            hiCut2[ch].setLowPass(sr, static_cast<double>(lastHiCutHz), 0.7071);
        }
    }

    void updateWearFilters(float wearAmount) noexcept
    {
        const double w = static_cast<double>(std::clamp(wearAmount, 0.0f, 1.0f));
        const double lpCutoff = 19500.0 * std::pow(2100.0 / 19500.0, w);
        const double hpCutoff = 20.0 * std::pow(140.0 / 20.0, w);
        lastWearCutoff = lpCutoff;
        for (int ch = 0; ch < 2; ++ch)
        {
            wearHpf[ch].setHighPass(sr, hpCutoff, 0.65);
            wearLpf[ch].setLowPass(sr, lpCutoff, 0.7071);
            wearLpf2[ch].setLowPass(sr, lpCutoff * 1.15, 0.7071);
        }
    }

    double sr = 44100.0;
    int channels = 2;

    std::array<std::vector<float>, 2> warpBuffer;
    std::array<int, 2> warpWritePos = { 0, 0 };
    int warpBufSize = 4096;
    double smoothedWarpDelay = 2.0;
    double currentWarpLfo = 0.0;

    std::array<std::vector<float>, 2> spinBuffer;
    int spinBufSize = 352800;
    int spinWritePos = 0;
    double spinReadPos = 0.0;
    double spinSpeed = 1.0;
    double spinProgress = 0.0;
    double spinUpStartSpeed = 1.0;
    double spinUpProgress = 1.0;
    float spinMix = 0.0f;
    bool wasSpinDown = false;

    double rpmPhase = 0.0;
    double humPhase = 0.0;
    float driftValue = 0.0f;
    float driftTarget = 0.0f;

    float scratchEnv = 0.0f;
    float scratchDecay = 0.98f;
    double scratchTriggerPhase = 0.27;
    bool scratchTriggeredThisRev = false;

    std::array<FastRng, 2> rng;
    FastRng sharedRng;

    std::array<Biquad, 2> loCut1, loCut2;
    std::array<Biquad, 2> hiCut1, hiCut2;
    std::array<Biquad, 2> wearHpf, wearLpf, wearLpf2;
    std::array<Biquad, 2> dustToneLpf;
    double currentLoCutQ = 0.7071;
    double currentHiCutQ = 0.32;

    std::array<Biquad, 2> mechRumbleFilter, mechWhirFilter;
    std::array<Biquad, 2> dustSharpFilter, dustWarmFilter, dustAirHpf;
    std::array<Biquad, 2> scratchThumpFilter, scratchTickFilter;
    std::array<Biquad, 2> elecHissHpf, elecHissLpf;
    std::array<Biquad, 2> lofiAntiAlias;

    std::array<DcBlocker, 2> eraDc, wearDc;
    float dcPole = 0.998f;

    std::array<float, 2> pinkB0 = { 0.0f, 0.0f };
    std::array<float, 2> pinkB1 = { 0.0f, 0.0f };
    std::array<float, 2> pinkB2 = { 0.0f, 0.0f };
    std::array<float, 2> dustPinkB0 = { 0.0f, 0.0f };
    std::array<float, 2> dustPinkB1 = { 0.0f, 0.0f };
    std::array<float, 2> dustPinkB2 = { 0.0f, 0.0f };
    std::array<float, 2> lofiHeld = { 0.0f, 0.0f };
    std::array<int, 2> lofiCounter = { 0, 0 };

    float glueEnv = 0.0f;
    float glueAttackCoeff = 0.002f;
    float glueReleaseCoeff = 0.0002f;

    int lastYearIndex = -1;
    double lastWearCutoff = -1.0;
    float lastLoCutHz = -1.0f;
    float lastHiCutHz = -1.0f;
    int filterUpdateCounter = 0;

    float smInGain = 1.0f;
    float smOutGain = 1.0f;
    float smMech = 0.0f;
    float smWear = 0.0f;
    float smElec = 0.0f;
    float smDust = 0.0f;
    float smScratch = 0.0f;
    float smWarp = 0.0f;
    float smFilterMix = 1.0f;
    float smLogLoCut = 2.9957f;
    float smLogHiCut = 9.9035f;
    float smGlue = 0.0f;

    float lastPeakL = 0.0f;
    float lastPeakR = 0.0f;
};

} // namespace groovedust
