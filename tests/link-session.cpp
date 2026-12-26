#include "LinkExchange.h"
#include "PlaylistStore.h"
#include <QAudioBufferOutput>
#include <QAudioBuffer>
#include <QMediaPlayer>
#include <QDataStream>
#include <cmath>
#include <QCoreApplication>
#include <QProcess>
#include <QTemporaryDir>
#include <QTimer>
#include <cstdio>
using namespace younglion::link;

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    if (app.arguments().value(1) == "--offline") {
        PlaylistStore store;
        if (!store.open(app.arguments().at(2)+"/playlists.sqlite", {}, {}, {})) return 11;
        const auto rows = store.rows("Offline test");
        if (rows.size()!=1) return 12;
        const auto url = rows.first().toMap().value("url").toUrl();
        if (describe(url.toLocalFile()).hash != app.arguments().at(3)) return 13;
        QAudioBufferOutput tap;
        QMediaPlayer player;
        player.setAudioBufferOutput(&tap);
        QObject::connect(&tap,&QAudioBufferOutput::audioBufferReceived,&app,[&](const QAudioBuffer &buffer) {
            if (!buffer.isValid()) return;
            for (int i=0;i<buffer.sampleCount();++i)
                if (std::abs(buffer.format().normalizedSampleValue(buffer.constData<char>() +
                        i*buffer.format().bytesPerSample())) > 0.02f) {
                    app.exit(0);
                    return;
                }
        });
        player.setSource(url);
        player.play();
        QTimer::singleShot(5000,&app,[&]{app.exit(14);});
        return app.exec();
    }
    QTemporaryDir temp;
    Identity identity;
    if (!temp.isValid() || !identity.open(temp.path())) return 1;
    const bool client = argc > 1;
    QProcess other;
    LinkSession session(identity);
    QObject::connect(&session, &LinkSession::compare, &app, [&](const QString &both) {
        if (both.size() != 129) return app.exit(2);
        if (client) {
            if (!both.startsWith(identity.pin()) || !both.endsWith(app.arguments().at(2))) return app.exit(3);
        } else if (!both.endsWith(identity.pin())) return app.exit(4);
        session.confirm();
    });
    LinkExchange exchange(session, temp.path());
    if (!exchange.open()) return 15;
    QString expected;
    QObject::connect(&exchange,&LinkExchange::offer,&app,[&](const QJsonObject &manifest) {
        expected = manifest.value("entries").toArray().first().toObject().value("hash").toString();
        exchange.approve(true);
    });
    QObject::connect(&exchange,&LinkExchange::failure,&app,[&](const QString &error) {
        qWarning() << error;
        app.exit(16);
    });
    QObject::connect(&exchange,&LinkExchange::acknowledged,&app,[&] { app.exit(0); });
    QObject::connect(&session, &LinkSession::connected, &app, [&] {
        if (!identity.trusted(session.peer(), session.peerPin())) return app.exit(5);
        if (!client) return;
        const auto source = temp.filePath("tone.wav");
        QFile file(source);
        if (!file.open(QIODevice::WriteOnly)) return app.exit(17);
        QDataStream out(&file);
        out.setByteOrder(QDataStream::LittleEndian);
        file.write("RIFF");
        out << quint32(36 + 320000);
        file.write("WAVEfmt ");
        out << quint32(16) << quint16(1) << quint16(1) << quint32(16000)
            << quint32(32000) << quint16(2) << quint16(16);
        file.write("data");
        out << quint32(320000);
        for (int i=0;i<160000;++i) out << qint16(5000*std::sin(i*0.125));
        file.close();
        exchange.share("Offline test", {QVariantMap{{"url",QUrl::fromLocalFile(source)},{"title","Generated tone"}}}, true);
        // Replace the source between preview and the first remote read.
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return app.exit(19);
        file.write("private replacement");
        file.close();
    });
    QObject::connect(&session, &LinkSession::failure, &app, [&](const QString &reason) {
        qWarning() << reason;
        app.exit(7);
    });
    QTimer::singleShot(12000, &app, [&] { app.exit(8); });
    if (client) {
        session.dial(QHostAddress::LocalHost, QHostAddress::LocalHost,
                     app.arguments().at(1).toUShort(), true);
    } else {
        if (!session.listen(QHostAddress::LocalHost, 0, true)) return 9;
        other.setProcessChannelMode(QProcess::ForwardedChannels);
        QObject::connect(&other, &QProcess::finished, &app, [&](int code) { app.exit(code); });
        other.start(app.applicationFilePath(), {QString::number(session.port()), identity.pin()});
    }
    const int result = app.exec();
    if (result || client) return result;
    session.stop();
    if (expected.isEmpty()) return 18;
    return QProcess::execute(app.applicationFilePath(), {"--offline", temp.path(), expected});
}
