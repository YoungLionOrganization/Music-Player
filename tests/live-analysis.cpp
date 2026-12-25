#include "LiveAnalysis.h"
#include <iostream>
#include <limits>

using younglion::Spectrogram;
using younglion::StereoScope;

int main()
{
    bool ok = true;
    const auto check = [&](bool result, const char *message) {
        if (!result) { std::cerr << message << '\n'; ok = false; }
    };
    constexpr double pi = 3.14159265358979323846;
    younglion::DisplayBudget budget;
    budget.observe(9000);
    check(budget.interval(33) == 33, "One expensive frame reduced quality");
    for (int i = 0; i < 12; ++i) budget.observe(9000);
    check(budget.interval(33) == 99 && budget.interval(50) == 150,
          "Sustained overload did not bound visual publication");
    for (int i = 0; i < 65; ++i) budget.observe(500);
    check(budget.interval(33) == 33, "Visual publication did not recover");
    Spectrogram fft;
    for (int rate : {22050, 44100, 48000, 96000}) {
        fft.reset();
        const int bin = int(std::round(1000.0 * Spectrogram::fftSize / rate));
        const double frequency = double(bin) * rate / Spectrogram::fftSize;
        std::vector<float> signal(rate);
        for (int i = 0; i < rate; ++i)
            signal[i] = float(0.5 * std::sin(2 * pi * frequency * i / rate));
        int rowCount = 0;
        Spectrogram::Row last{};
        for (int i = 0; i < rate; i += 173)
            fft.append(signal.data() + i, std::min(173, rate - i), rate,
                [&](const Spectrogram::Row &row) { last = row; ++rowCount; });
        const auto peak = std::max_element(last.begin(), last.end());
        const double center = 40 * std::pow(fft.maxFrequency() / 40.0,
            (double(peak - last.begin()) + 0.5) / Spectrogram::bandCount);
        check(rowCount >= 20 && rowCount <= 26, "FFT cadence is incorrect");
        check(std::abs(std::log(center / frequency)) < 0.16, "Tone mapped to wrong log frequency");
        check(std::abs(*peak - 20 * std::log10(0.5)) < 0.4, "Hann amplitude normalization failed");
        check(fft.maxFrequency() <= rate / 2.0, "Frequency exceeds Nyquist");
    }
    fft.reset();
    std::vector<float> silence(48000, 0);
    int silenceRows = 0;
    fft.append(silence.data(), int(silence.size()), 48000, [&](const Spectrogram::Row &row) {
        ++silenceRows;
        for (float value : row)
            check(value == -80, "Silence must be at the dB floor");
    });
    check(silenceRows > 0, "No silence rows");
    int resetRows = 0;
    fft.append(silence.data(), 100, 44100, [&](const Spectrogram::Row &) { ++resetRows; });
    check(resetRows == 0, "Sample rate change retained previous FFT window");

    std::vector<float> l(4096), r(4096);
    for (int i = 0; i < int(l.size()); ++i)
        l[i] = float(std::sin(2 * pi * i / 64));
    r = l;
    auto stereo = StereoScope::from(l.data(), r.data(), int(l.size()));
    check(stereo.correlationValid && std::abs(stereo.correlation - 1) < 1e-6, "Mono correlation");
    check(stereo.points.size() == StereoScope::pointLimit, "Stereo point budget");
    for (const auto &point : stereo.points)
        check(point.side == 0, "Mono should draw a vertical line");
    for (size_t i = 0; i < l.size(); ++i) r[i] = -l[i];
    stereo = StereoScope::from(l.data(), r.data(), int(l.size()));
    check(stereo.correlationValid && std::abs(stereo.correlation + 1) < 1e-6, "Opposite phase correlation");
    for (const auto &point : stereo.points)
        check(point.mid == 0, "Opposite phase should draw a horizontal line");
    for (size_t i = 0; i < l.size(); ++i) r[i] = float(std::cos(2 * pi * i / 64));
    stereo = StereoScope::from(l.data(), r.data(), int(l.size()));
    check(stereo.correlationValid && std::abs(stereo.correlation) < 1e-6, "Quadrature correlation");
    std::fill(r.begin(), r.end(), 0);
    stereo = StereoScope::from(l.data(), r.data(), int(l.size()));
    check(!stereo.correlationValid && stereo.hasSignal && stereo.balance == -1, "One silent channel");
    std::fill(l.begin(), l.end(), 0);
    stereo = StereoScope::from(l.data(), r.data(), int(l.size()));
    check(!stereo.correlationValid && !stereo.hasSignal, "Silence correlation must be undefined");
    l[0] = std::numeric_limits<float>::quiet_NaN();
    r[0] = std::numeric_limits<float>::infinity();
    stereo = StereoScope::from(l.data(), r.data(), int(l.size()));
    check(!stereo.hasSignal && stereo.leftPeak == 0 && stereo.rightPeak == 0, "Non-finite PCM must be sanitized");
    return ok ? 0 : 1;
}
