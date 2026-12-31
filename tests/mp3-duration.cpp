#include "Mp3Duration.h"

#include <QDebug>
#include <QFuture>
#include <QTemporaryDir>

int main()
{
    QTemporaryDir data;
    if (!data.isValid()) return 1;
    const auto path = data.filePath("headers.mp3");
    QPromise<qint64> job;
    job.start();
    // Synthetic headers exercise the scanner only. Playback uses real MP3s.
    auto verify = [&](const char *name, const QByteArray &input, qint64 expected = 0) {
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(input) != input.size()) return false;
        file.close();
        const auto actual = younglion::unindexedMp3Duration(path, job);
        if (actual != expected) qCritical() << name << "expected" << expected << "got" << actual;
        return actual == expected;
    };
    // MPEG-1 Layer III, 44.1 kHz, 128 and 160 kbps with one padding byte.
    const auto a = QByteArray::fromHex("fffb9000").leftJustified(417, 0);
    const auto b = QByteArray::fromHex("fffba200").leftJustified(523, 0);
    const auto variable = a + b;
    const auto tag = QByteArray::fromHex("49443304000000000100") + QByteArray(128, 0);
    bool ok = verify("two frames", variable, 52);
    ok &= verify("ID3v2 and ID3v1", tag + variable + QByteArray("TAG").leftJustified(128, 0), 52);
    ok &= verify("constant bitrate", a + a);
    ok &= verify("truncated", variable.chopped(1));
    ok &= verify("partial header", variable + a.left(3));
    ok &= verify("invalid tag size", QByteArray::fromHex("49443304000080000000") + variable);
    ok &= verify("reserved rate", variable + QByteArray::fromHex("fffb9c00"));
    for (const auto *marker : {"Xing", "Info", "VBRI"}) {
        auto indexed = variable;
        indexed.replace(36, 4, marker);
        ok &= verify(marker, indexed);
    }
    job.future().cancel();
    ok &= verify("cancelled", variable);
    job.finish();
    return ok ? 0 : 1;
}
