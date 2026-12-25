#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <vector>

namespace younglion {

// Adapt only display publication. PCM collection and spectrogram timing
// are independent of rendering load. Recover more slowly than we back off.
class DisplayBudget {
public:
    void observe(long long microseconds)
    {
        expensive = microseconds >= 4000 ? expensive + 1 : 0;
        cheap = microseconds < 2000 ? cheap + 1 : 0;
        if (expensive >= 3) {
            factor = std::min(3, factor + 1);
            expensive = 0;
        } else if (cheap >= 30) {
            factor = std::max(1, factor - 1);
            cheap = 0;
        }
    }
    int interval(int base) const { return base * factor; }

private:
    int factor = 1, expensive = 0, cheap = 0;
};

// Independent analysis for the spectrogram and stereo phase display.
// Keep existing plugin waveform/spectrum contracts intact.
class Spectrogram
{
public:
    static constexpr int fftSize = 4096;
    static constexpr int bandCount = 96;
    static constexpr int rowsPerSecond = 25;
    using Row = std::array<float, bandCount>;
    void reset() { m_write = m_count = m_since = m_rate = 0; }
    double maxFrequency() const { return std::min(16000.0, m_rate * 0.45); }
    double interval() const { return m_rate > 0 ? double(hop()) / m_rate : 0.04; }

    template<typename Emit>
    void append(const float *data, int count, int rate, Emit emitRow)
    {
        if (!data || count <= 0 || rate < 100)
            return;
        if (rate != m_rate) { reset(); m_rate = rate; }
        for (int i = 0; i < count; ++i) {
            const float value = std::isfinite(data[i]) ? std::clamp(data[i], -1.0f, 1.0f) : 0.0f;
            m_pcm[m_write] = value;
            m_write = (m_write + 1) % fftSize;
            m_count = std::min(fftSize, m_count + 1);
            ++m_since;
            if (m_count >= fftSize && m_since >= hop()) {
                m_since = 0;
                emitRow(transform());
            }
        }
    }

private:
    static constexpr double pi = 3.14159265358979323846;
    int hop() const { return std::max(1, m_rate / rowsPerSecond); }
    Row transform()
    {
        // Precompute window and bit reversal once for the fixed FFT size.
        static const auto window = [] {
            std::array<double, fftSize> w{};
            for (int i = 0; i < fftSize; ++i)
                w[i] = 0.5 - 0.5 * std::cos(2 * pi * i / (fftSize - 1));
            return w;
        }();
        static const auto reverse = [] {
            std::array<int, fftSize> indices{};
            for (int i = 0; i < fftSize; ++i) {
                int value = i, reversed = 0;
                for (int bit = 1; bit < fftSize; bit <<= 1) {
                    reversed = (reversed << 1) | (value & 1);
                    value >>= 1;
                }
                indices[i] = reversed;
            }
            return indices;
        }();
        static const auto twiddles = [] {
            std::array<std::complex<double>, fftSize / 2> result{};
            for (int k = 0; k < fftSize / 2; ++k)
                result[k] = std::polar(1.0, -2 * pi * k / fftSize);
            return result;
        }();
        for (int i = 0; i < fftSize; ++i)
            m_fft[reverse[i]] = m_pcm[(m_write + i) % fftSize] * window[i];
        for (int span = 2; span <= fftSize; span *= 2) {
            const int half = span / 2;
            for (int start = 0; start < fftSize; start += span)
                for (int j = 0; j < half; ++j) {
                    const auto a = m_fft[start + j];
                    const auto b = m_fft[start + j + half] * twiddles[j * fftSize / span];
                    m_fft[start + j] = a + b;
                    m_fft[start + j + half] = a - b;
                }
        }
        Row out{};
        const double ratio = std::max(1.01, maxFrequency() / 40.0);
        const double normalization = 4.0 / (fftSize - 1); // Hann coherent gain
        for (int band = 0; band < bandCount; ++band) {
            const double lo = 40 * std::pow(ratio, double(band) / bandCount) * fftSize / m_rate;
            const double hi = 40 * std::pow(ratio, double(band + 1) / bandCount) * fftSize / m_rate;
            const int first = std::max(1, int(std::ceil(lo)));
            const int last = std::min(fftSize / 2, int(std::ceil(hi)) - 1);
            double amplitude = 0;
            for (int bin = first; bin <= last; ++bin)
                amplitude = std::max(amplitude, std::abs(m_fft[bin]) * normalization);
            // Narrow log bands can lie between adjacent FFT bins.
            if (last < first) {
                const double bin = std::sqrt(lo * hi);
                const int index = std::clamp(int(bin), 1, fftSize / 2 - 1);
                const double fraction = std::clamp(bin - index, 0.0, 1.0);
                amplitude = (std::abs(m_fft[index]) * (1 - fraction)
                             + std::abs(m_fft[index + 1]) * fraction) * normalization;
            }
            out[band] = float(std::clamp(20 * std::log10(std::max(1e-8, amplitude)), -80.0, 0.0));
        }
        return out;
    }

    std::array<float, fftSize> m_pcm{};
    std::array<std::complex<double>, fftSize> m_fft{};
    int m_write = 0, m_count = 0, m_since = 0, m_rate = 0;
};

struct StereoScope
{
    static constexpr int pointLimit = 512;
    struct Point { float side, mid; };
    std::vector<Point> points;
    double correlation = 0, leftPeak = 0, rightPeak = 0, balance = 0;
    bool hasSignal = false, correlationValid = false;

    static StereoScope from(const float *left, const float *right, int count)
    {
        StereoScope frame;
        if (!left || !right || count <= 0)
            return frame;
        const auto clean = [](float v) { return std::isfinite(v) ? std::clamp(v, -1.0f, 1.0f) : 0.0f; };
        double ll = 0, rr = 0, lr = 0;
        for (int i = 0; i < count; ++i) {
            const double l = clean(left[i]), r = clean(right[i]);
            ll += l * l; rr += r * r; lr += l * r;
            frame.leftPeak = std::max(frame.leftPeak, std::abs(l));
            frame.rightPeak = std::max(frame.rightPeak, std::abs(r));
        }
        frame.hasSignal = (ll + rr) / count > 1e-10;
        frame.correlationValid = ll > 1e-10 && rr > 1e-10;
        if (frame.correlationValid)
            frame.correlation = std::clamp(lr / std::sqrt(ll * rr), -1.0, 1.0);
        if (ll + rr > 1e-10)
            frame.balance = (rr - ll) / (rr + ll);
        const int points = std::min(pointLimit, count);
        frame.points.reserve(points);
        for (int i = 0; i < points; ++i) {
            const int index = i * (count - 1) / std::max(1, points - 1);
            const float l = clean(left[index]), r = clean(right[index]);
            frame.points.push_back({(r - l) * 0.5f, (l + r) * 0.5f});
        }
        return frame;
    }
};

} // namespace younglion
