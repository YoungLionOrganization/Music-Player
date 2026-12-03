#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace younglion {

// A bounded mono PCM history for the live oscilloscope. It is intentionally
// separate from the existing 96-value plugin waveform and spectrum analysis.
class WaveformScope
{
public:
    static constexpr int pointLimit = 384;
    static constexpr int historyLimit = 16384;
    struct Point {
        float minimum;
        float maximum;
        float mean;
    };
    struct Frame {
        std::vector<Point> points;
        float peak = 0;
        float rms = 0;
        double milliseconds = 0;
        bool triggered = false;
    };

    void reset()
    {
        m_count = m_write = m_capacity = m_rate = 0;
    }

    static int capacityForRate(int rate)
    {
        return std::min(historyLimit, std::max(2, int(std::min(0.055 * rate, double(historyLimit)))));
    }

    void append(const float *samples, int count, int rate)
    {
        if (samples)
            appendGenerated(count, rate, [samples](int index) { return samples[index]; });
    }

    template<typename Sample>
    void appendGenerated(int count, int rate, Sample sample)
    {
        if (count <= 0 || rate <= 0)
            return;
        if (rate != m_rate) {
            reset();
            m_rate = rate;
            m_capacity = capacityForRate(rate);
        }
        const int take = std::min(count, m_capacity);
        // Mirrored ring: newest history is always contiguous, without
        // moving old samples or allocating on each decoder callback.
        for (int i = count - take; i < count; ++i) {
            const float value = sample(i);
            const float clean = std::isfinite(value) ? std::clamp(value, -1.0f, 1.0f) : 0.0f;
            m_history[m_write] = m_history[m_write + m_capacity] = clean;
            if (++m_write == m_capacity)
                m_write = 0;
        }
        m_count = std::min(m_capacity, m_count + take);
    }

    Frame frame() const
    {
        Frame out;
        frame(out);
        return out;
    }

    void frame(Frame &out) const
    {
        out.points.clear();
        out.peak = out.rms = 0;
        out.milliseconds = 0;
        out.triggered = false;
        const int available = m_count;
        if (available < 2 || m_rate <= 0)
            return;
        const float *history = m_history.data() + m_write + m_capacity - available;
        const int length = std::min(available, std::max(2, int(std::min(0.024 * m_rate, double(historyLimit)))));
        const int latest = available - length;
        int begin = latest;
        // Keep a small pre-trigger section. Select a recent rising zero
        // crossing preceded by a negative excursion and followed by a
        // positive excursion; reject tiny near-silence crossings.
        const int pre = length / 8;
        const int search = std::min(latest, int(std::min(0.012 * m_rate, double(historyLimit))));
        const int radius = std::max(2, std::min(64, m_rate / 1500));
        for (int crossing = latest + pre; search > 0 && crossing > std::max(pre, latest + pre - search); --crossing) {
            if (history[crossing - 1] >= 0 || history[crossing] < 0)
                continue;
            const int first = std::max(0, crossing - radius);
            const int last = std::min(available, crossing + radius + 1);
            const auto low = *std::min_element(history + first, history + crossing);
            const auto high = *std::max_element(history + crossing, history + last);
            if (low < -0.008f && high > 0.008f) {
                begin = crossing - pre;
                out.triggered = true;
                break;
            }
        }
        const int points = std::min(pointLimit, length);
        out.points.reserve(points);
        double energy = 0;
        for (int i = 0; i < points; ++i) {
            const int start = begin + i * length / points;
            const int end = begin + (i + 1) * length / points;
            float low = history[start], high = low;
            double sum = 0;
            for (int j = start; j < end; ++j) {
                const float sample = history[j];
                low = std::min(low, sample);
                high = std::max(high, sample);
                sum += sample;
                energy += double(sample) * sample;
            }
            out.peak = std::max(out.peak, std::max(std::abs(low), std::abs(high)));
            out.points.push_back({low, high, float(sum / (end - start))});
        }
        out.rms = float(std::sqrt(energy / length));
        out.milliseconds = 1000.0 * length / m_rate;
    }

private:
    std::array<float, historyLimit * 2> m_history{};
    int m_count = 0, m_write = 0, m_capacity = 0, m_rate = 0;
};

} // namespace younglion
