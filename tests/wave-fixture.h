#pragma once

#include <QDataStream>
#include <QFile>
#include <cstdio>

// Valid, quiet PCM fixtures for anything that reaches QMediaPlayer. Empty
// files are appropriate only for large enumeration tests, not playback.
inline bool writeWave(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        std::fprintf(stderr, "Cannot create WAV fixture: %s\n", qPrintable(file.errorString()));
        return false;
    }
    QDataStream out(&file);
    out.setByteOrder(QDataStream::LittleEndian);
    constexpr quint32 sampleRate = 16000;
    constexpr quint32 bytes = sampleRate * 2;
    out.writeRawData("RIFF",4);
    out << quint32(36+bytes);
    out.writeRawData("WAVEfmt ",8);
    out << quint32(16) << quint16(1) << quint16(1) << sampleRate
        << quint32(sampleRate*2) << quint16(2) << quint16(16);
    out.writeRawData("data",4);
    out << bytes;
    const QByteArray silence(bytes, char(0));
    return out.writeRawData(silence.constData(),silence.size()) == silence.size()
        && out.status() == QDataStream::Ok && file.flush();
}
