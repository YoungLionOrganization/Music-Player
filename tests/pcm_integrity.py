"""Quarter-second S16 reference signals for the Linux output monitor."""
from array import array
import math


def stereo_tone(rate, frequency):
    return array("h", (round(6000 * math.sin(math.tau * hz * i / rate))
                       for i in range(rate // 4) for hz in (frequency, 2 * frequency)))


def longest_silence(samples):
    longest = current = 0
    for sample in samples:
        current = 0 if sample else current + 1
        longest = max(longest, current)
    return longest


def check_stereo(samples, rate, frequency):
    if len(samples) != 2 * (rate // 4):
        raise ValueError(f"Expected {rate // 4} stereo frames, got {len(samples)} samples")
    results = []
    for index, hz in enumerate((frequency, 2 * frequency)):
        channel = samples[index::2]
        rms = math.sqrt(sum(x * x for x in channel) / len(channel))
        peak = max(map(abs, channel))
        gap = longest_silence(channel)
        # Each window covers an integer number of cycles. Project onto both
        # quadratures so that capture can start at any phase.
        step = math.tau * hz / rate
        amplitude = 2 * math.hypot(*(sum(x * f(step * i) for i, x in enumerate(channel))
                                     for f in (math.sin, math.cos))) / len(channel)
        share = 0 if not rms else amplitude ** 2 / (2 * rms ** 2)
        report = (f"channel {index} {hz} Hz, RMS {rms:.2f}, peak {peak}, "
                  f"longest zero run {gap} frames, tone power {share:.1%}")
        if rms < 100 or peak >= 32767 or gap * 100 >= rate or share < 0.90:
            raise ValueError(report)
        results.append(report)
    return results
