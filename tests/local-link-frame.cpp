#include "LocalLinkFrame.h"
#include <QFile>
#include <QJsonArray>
#include <cstdio>

int main(int argc, char **argv)
{
    if (argc != 2) return 1;
    QFile file(QString::fromLocal8Bit(argv[1]));
    if (!file.open(QIODevice::ReadOnly)) return 1;
    const auto cases = QJsonDocument::fromJson(file.readAll()).array();
    if (cases.size() < 12) return 1;
    for (const auto &item : cases) {
        const auto test = item.toObject();
        const auto wire = QByteArray::fromHex(test.value("wire").toString().toLatin1());
        for (qsizetype split = 0; split <= wire.size(); ++split) {
            younglion::link::FrameReader reader;
            QByteArrayView first(wire.constData(), split);
            QByteArrayView rest = QByteArrayView(wire).sliced(split);
            reader.consume(first);
            reader.consume(rest);
            const bool ok = reader.ready() && first.isEmpty() && rest.isEmpty();
            if (ok != test.value("ok").toBool() ||
                (ok && younglion::link::encode(reader.kind(), reader.payload()) != wire)) {
                std::fprintf(stderr, "Frame %s failed at split %lld\n",
                             qPrintable(test.value("name").toString()), static_cast<long long>(split));
                return 1;
            }
        }
    }
    const auto frame = younglion::link::encode(2, QByteArray(262144, 'x'));
    if (frame.size() != 262149 || !younglion::link::encode(2, QByteArray(262145,'x')).isEmpty()) return 1;
    const auto both = frame + frame;
    QByteArrayView remaining(both);
    for (int count = 0; count < 2; ++count) {
        younglion::link::FrameReader reader;
        reader.consume(remaining);
        if (!reader.ready() || reader.payload().size() != 262144) return 1;
    }
    return remaining.isEmpty() ? 0 : 1;
}
