#pragma once

#include <QFile>
#include <QFileInfo>
#include <QPromise>

namespace younglion {
// Return zero unless the complete audio region is an unindexed Layer III
// stream with changing bitrates. Never infer a duration from a partial scan.
inline qint64 unindexedMp3Duration(const QString &path, const QPromise<qint64> &job)
{
    if (job.isCanceled() || !QFileInfo(path).isFile()) return 0;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.isSequential()) return 0;
    const qint64 size = file.size();
    if (size < 10 || size > 64 * 1024 * 1024) return 0;

    const auto tag = file.peek(10);
    if (tag.startsWith("ID3")) {
        if (tag.size() != 10) return 0;
        // ID3v2 stores the tag size in four seven-bit bytes.
        int length = 0;
        for (int i = 6; i < 10; ++i) {
            const auto byte = quint8(tag[i]);
            if (byte & 0x80) return 0;
            length = (length << 7) | byte;
        }
        const int footer = tag[3] == 4 && (tag[5] & 0x10) ? 10 : 0;
        if (length + 10 + footer > size || !file.seek(length + 10 + footer)) return 0;
    }

    constexpr int rates[] = {44100, 48000, 32000};
    constexpr int mpeg1[] = {0,32,40,48,56,64,80,96,112,128,160,192,224,256,320};
    constexpr int mpeg2[] = {0,8,16,24,32,40,48,56,64,80,96,112,128,144,160};
    int frames = 0, rate = 0, firstBitrate = 0, samples = 0;
    bool variable = false;
    while (file.pos() < size) {
        if (job.isCanceled() || frames >= 250000) return 0;
        const auto remaining = size - file.pos();
        if (remaining == 128 && file.peek(3) == "TAG") break; // ID3v1
        unsigned char header[4];
        if (file.read(reinterpret_cast<char *>(header), 4) != 4 ||
            header[0] != 0xff || (header[1] & 0xe6) != 0xe2) return 0;
        const int version = (header[1] >> 3) & 3;
        const int index = header[2] >> 4;
        const int frequency = (header[2] >> 2) & 3;
        if (version == 1 || index == 0 || index == 15 || frequency == 3) return 0;
        const int hz = rates[frequency] / (version == 3 ? 1 : version == 2 ? 2 : 4);
        const int kbps = version == 3 ? mpeg1[index] : mpeg2[index];
        const int bytes = (version == 3 ? 144000 : 72000) * kbps / hz + ((header[2] >> 1) & 1);
        if (bytes > remaining) return 0;
        if (!frames) {
            // Index markers follow the CRC and version/channel-specific side information.
            const auto prefix = file.peek(qMin(38, bytes - 4));
            if (prefix.contains("Xing") || prefix.contains("Info") || prefix.contains("VBRI")) return 0;
            rate = hz;
            firstBitrate = kbps;
            samples = version == 3 ? 1152 : 576;
        }
        if (hz != rate || file.skip(bytes - 4) != bytes - 4) return 0;
        if (kbps != firstBitrate) variable = true;
        ++frames;
    }
    if (!variable || file.size() != size) return 0;
    return (qint64(frames) * samples * 1000 + rate / 2) / rate;
}
}
