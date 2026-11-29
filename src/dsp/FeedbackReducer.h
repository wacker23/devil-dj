#pragma once

#include <array>
#include <complex>
#include <vector>

namespace devildj::dsp
{

// Microphone feedback reducer (P7-03): finds a howl - one frequency standing far above the rest of the spectrum
// and staying there - and puts a narrow notch on it. Every kHop samples a 2048-point spectrum (Hann window) of the
// last 2048 input samples; a peak between 150 Hz and 10 kHz that is kRatioDb above the spectrum's mean and louder
// than kMinLevelDb, at the same frequency (within a bin of the first) for kFrames spectra in a row (~256 ms at 48 kHz), gets a notch (-12 dB,
// Q 24); found again on a notch, that notch goes 6 dB deeper (to -30 dB). Up to kMaxNotches; reset() clears them.
// It must also stand kDominanceDb above the next strongest peak: a chord or a voice's harmonics have company, a
// howl doesn't. The detector hears the output (after the notches), so a howl that is still there deepens its notch.
// Mono. prepare() allocates; process() doesn't (real-time safe).
class FeedbackReducer
{
public:
    static constexpr int kFftOrder = 11;
    static constexpr int kFftSize = 1 << kFftOrder; // 2048
    static constexpr int kHop = kFftSize / 2;
    static constexpr int kMaxNotches = 6;
    static constexpr double kRatioDb = 30.0;
    static constexpr double kDominanceDb = 12.0; // above the next strongest peak (more than 4 bins away)
    static constexpr double kMinLevelDb = -45.0; // the peak bin, dBFS (sine amplitude)
    static constexpr int kFrames = 12; // ~256 ms at 48 kHz, within a bin of where it started
    static constexpr double kNotchStartDb = -12.0, kNotchStepDb = -6.0, kNotchMaxDb = -30.0, kNotchQ = 24.0;

    void prepare(double sampleRate, int maxBlockSize);
    void reset() noexcept; // no notches, fresh detector
    void process(float* samples, int numSamples) noexcept;

    void setEnabled(bool on) noexcept { enabled = on; }
    bool isEnabled() const noexcept { return enabled; }

    struct Notch
    {
        double frequency = 0.0;
        double gainDb = 0.0;
    };
    int notchCount() const noexcept { return numNotches; }
    Notch notch(int i) const noexcept { return notches[static_cast<std::size_t>(i)].info; }

private:
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        double z1 = 0, z2 = 0;
        float process(float x) noexcept
        {
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return static_cast<float>(y);
        }
    };
    struct NotchSlot
    {
        Notch info;
        Biquad filter;
    };
    void analyse() noexcept;
    void addOrDeepen(double frequency) noexcept;
    void design(NotchSlot& n) const noexcept;
    void fft(std::complex<double>* data) const noexcept;

    double sampleRate = 48000.0;
    bool enabled = true;
    std::vector<float> history;    // the last kFftSize input samples (ring)
    int writePos = 0, sinceAnalysis = 0;
    std::vector<double> window;
    std::vector<std::complex<double>> buffer, twiddles;
    std::vector<int> bitReverse;
    std::vector<double> magnitude;
    int candidateBin = -1, candidateFrames = 0;
    std::array<NotchSlot, kMaxNotches> notches{};
    int numNotches = 0;
};

} // namespace devildj::dsp
