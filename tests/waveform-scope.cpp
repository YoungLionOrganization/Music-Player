#include "WaveformScope.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

using younglion::WaveformScope;

namespace {
bool expect(bool condition, const char *description)
{
    if (!condition)
        std::cerr << description << '\n';
    return condition;
}

bool valid(const WaveformScope::Frame &frame)
{
    if (frame.points.empty() || frame.points.size() > WaveformScope::pointLimit)
        return false;
    for (const auto &p : frame.points)
        if (!std::isfinite(p.minimum) || !std::isfinite(p.maximum) || !std::isfinite(p.mean)
            || p.minimum < -1 || p.maximum > 1 || p.minimum > p.mean + 1e-6f
            || p.mean > p.maximum + 1e-6f)
            return false;
    return std::isfinite(frame.peak) && std::isfinite(frame.rms)
        && frame.peak >= frame.rms && frame.peak <= 1;
}
}

int main()
{
    WaveformScope scope;
    bool ok = expect(scope.frame().points.empty(), "Empty scope produced samples");

    // Silence must not falsely trigger or report energy.
    std::vector<float> silence(2640, 0);
    scope.append(silence.data(), int(silence.size()), 48000);
    auto frame = scope.frame();
    ok &= expect(valid(frame) && frame.peak == 0 && frame.rms == 0
                 && !frame.triggered && std::abs(frame.milliseconds - 24) < 0.001,
                 "Silence or time window is incorrect");

    // A one-sample transient must survive grouping even if its mean is small.
    scope.reset();
    std::vector<float> impulse(1152, 0);
    impulse[601] = -0.95f;
    impulse[602] = 0.8f;
    scope.append(impulse.data(), int(impulse.size()), 48000);
    frame = scope.frame();
    float minimum = 0, maximum = 0;
    for (const auto &point : frame.points) {
        minimum = std::min(minimum, point.minimum);
        maximum = std::max(maximum, point.maximum);
    }
    ok &= expect(valid(frame) && minimum == -0.95f && maximum == 0.8f
                 && std::abs(frame.peak - 0.95f) < 1e-6f
                 && std::abs(frame.rms - std::sqrt((0.95 * 0.95 + 0.8 * 0.8) / 1152)) < 1e-6,
                 "Transient or RMS was lost");

    // A repeatable sine wave should align its rising crossing to the
    // pre-trigger position, independent of audio buffer boundaries.
    const double pi = std::acos(-1.0);
    for (int rate : {44100, 48000, 96000, 192000}) {
        scope.reset();
        std::vector<float> tone(rate / 10);
        for (size_t i = 0; i < tone.size(); ++i)
            tone[i] = float(0.6 * std::sin(2 * pi * 440 * i / rate + 0.7));
        for (size_t offset = 0; offset < tone.size(); offset += 197) {
            const int count = int(std::min<size_t>(197, tone.size() - offset));
            scope.append(tone.data() + offset, count, rate);
        }
        frame = scope.frame();
        bool rising = false;
        const int center = int(frame.points.size()) / 8;
        for (int i = std::max(1, center - 2); i < std::min(int(frame.points.size()), center + 4); ++i)
            if (frame.points[i - 1].mean < 0 && frame.points[i].mean >= 0)
                rising = true;
        ok &= expect(valid(frame) && frame.triggered && rising
                     && std::abs(frame.milliseconds - 24) <= 1000.0 / rate
                     && std::abs(frame.peak - 0.6) < 0.002
                     && std::abs(frame.rms - 0.6 / std::sqrt(2.0)) < 0.025,
                     "Sine wave alignment, amplitude or sample-rate handling failed");
    }

    // Compare wrapped incremental history with a contiguous block and
    // verify that repeated frame extraction reuses its allocated storage.
    scope.reset();
    std::vector<float> wrapped(22000);
    for (size_t i = 0; i < wrapped.size(); ++i)
        wrapped[i] = float(0.5 * std::sin(i * 0.039) + 0.2 * std::cos(i * 0.017));
    for (size_t i = 0; i < wrapped.size(); i += 137)
        scope.appendGenerated(int(std::min<size_t>(137, wrapped.size() - i)), 48000,
                              [&](int j) { return wrapped[i + j]; });
    WaveformScope contiguous;
    contiguous.append(wrapped.data(), int(wrapped.size()), 48000);
    const auto expected = contiguous.frame();
    scope.frame(frame);
    ok &= expect(frame.points.size() == expected.points.size() && frame.triggered == expected.triggered,
                 "Wrapped scope frame size or trigger differs");
    if (frame.points.size() == expected.points.size()) {
        for (size_t i = 0; i < frame.points.size(); ++i) {
            const auto &a = frame.points[i];
            const auto &b = expected.points[i];
            ok &= expect(a.minimum == b.minimum && a.maximum == b.maximum && a.mean == b.mean,
                         "Wrapped ring changed PCM values");
        }
    }
    const auto *storage = frame.points.data();
    scope.frame(frame);
    ok &= expect(frame.points.data() == storage && frame.peak == expected.peak && frame.rms == expected.rms,
                 "Reusable frame allocation or measurements changed");

    // Short buffers and format changes cannot carry old audio into the scope.
    const float malformed[] = {std::numeric_limits<float>::infinity(), 2.0f, -2.0f,
                               std::numeric_limits<float>::quiet_NaN()};
    scope.append(malformed, 4, 8000);
    frame = scope.frame();
    ok &= expect(valid(frame) && frame.points.size() == 4 && frame.peak == 1
                 && frame.points.front().mean == 0 && frame.points.back().mean == 0
                 && !frame.triggered, "Format reset or malformed PCM handling failed");
    scope.reset();
    ok &= expect(scope.frame().points.empty(), "Reset retained previous waveform");
    return ok ? 0 : 1;
}
