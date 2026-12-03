#pragma once

#include <algorithm>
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
        m_history.clear();
        m_rate = 0;
    }

    void append(const float *samples, int count, int rate)
    {
        if (!samples || count <= 0 || rate <= 0)
            return;
        if (rate != m_rate) {
            reset();
            m_rate = rate;
        }
        const int capacity = std::min(historyLimit, std::max(2, int(std::min(0.055 * rate, double(historyLimit)))));
        const int take = std::min(count, capacity);
        const int discard = std::max(0, int(m_history.size()) + take - capacity);
        if (discard)
            m_history.erase(m_history.begin(), m_history.begin() + discard);
        for (int i = count - take; i < count; ++i) {
            const float value = samples[i];
            m_history.push_back(std::isfinite(value) ? std::clamp(value, -1.0f, 1.0f) : 0.0f);
        }
    }

    Frame frame() const
    {
        Frame out;
        const int available = int(m_history.size());
        if (available < 2 || m_rate <= 0)
            return out;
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
            if (m_history[crossing - 1] >= 0 || m_history[crossing] < 0)
                continue;
            const int first = std::max(0, crossing - radius);
            const int last = std::min(available, crossing + radius + 1);
            const auto low = *std::min_element(m_history.begin() + first, m_history.begin() + crossing);
            const auto high = *std::max_element(m_history.begin() + crossing, m_history.begin() + last);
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
            float low = m_history[start], high = low;
            double sum = 0;
            for (int j = start; j < end; ++j) {
                const float sample = m_history[j];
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
        return out;
    }

private:
    std::vector<float> m_history;
    int m_rate = 0;
};

} // namespace younglion
