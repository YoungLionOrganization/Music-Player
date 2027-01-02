"""Negative controls for the private stereo monitor check."""
from array import array
import unittest

from pcm_integrity import check_stereo, stereo_tone


class MonitorTest(unittest.TestCase):
    def test_reference(self):
        for rate in (44100, 48000):
            with self.subTest(rate=rate):
                check_stereo(stereo_tone(rate, 440), rate, 440)

    def test_bad_capture(self):
        for rate in (44100, 48000):
            original = stereo_tone(rate, 440)
            left, right = original[::2], original[1::2]
            for fault in ("missing", "swapped", "duplicated", "positive rail", "negative rail",
                          "dropout", "short"):
                with self.subTest(rate=rate, fault=fault):
                    samples = original[:]
                    if fault == "missing":
                        samples[1::2] = array("h", [0]) * len(right)
                    elif fault == "swapped":
                        samples[::2], samples[1::2] = right, left
                    elif fault == "duplicated":
                        samples[1::2] = left
                    elif fault == "positive rail":
                        samples[123] = 32767
                    elif fault == "negative rail":
                        samples[124] = -32768
                    elif fault == "dropout":
                        samples[1000:1000 + 2 * (rate // 100):2] = array("h", [0]) * (rate // 100)
                    else:
                        samples.pop()
                    with self.assertRaises(ValueError):
                        check_stereo(samples, rate, 440)


if __name__ == "__main__":
    unittest.main()
