#include "LinkExport.h"
#include <QAudioBuffer>
#include <QAudioDecoder>
#include <QDataStream>
#include <QEventLoop>
#include <QFileInfo>
#include <QThread>
#include <QTimer>
#include <QUrl>
#include <QtEndian>
#include <cmath>

namespace younglion::link {
static bool convert(const QString &source,const QString &destination,qint64 budget)
{
    QFile input(source), output(destination);
    if (!input.open(QIODevice::ReadOnly) || !output.open(QIODevice::WriteOnly|QIODevice::NewOnly))
        return false;
    QEventLoop loop;
    QAudioDecoder decoder;
    QTimer interrupt;
    QObject::connect(&interrupt,&QTimer::timeout,&loop,[&] {
        if (QThread::currentThread()->isInterruptionRequested()) loop.quit();
    });
    interrupt.start(100);
    QTimer timeout;
    timeout.setSingleShot(true);
    timeout.setInterval(30000);
    bool complete = false, rejected = false;
    const auto fail = [&] { rejected=true; loop.quit(); };
    int channels = 0, rate = 0;
    QObject::connect(&timeout,&QTimer::timeout,&loop,fail);
    QObject::connect(&decoder,qOverload<QAudioDecoder::Error>(&QAudioDecoder::error),
                     &loop,fail);
    QObject::connect(&decoder,&QAudioDecoder::finished,&loop,[&]{ complete=true; loop.quit(); });
    QObject::connect(&decoder,&QAudioDecoder::bufferReady,&loop,[&] {
        const auto buffer = decoder.read();
        const auto format = buffer.format();
        if (!buffer.isValid() || buffer.sampleCount()>1048576 ||
            output.pos()+2LL*buffer.sampleCount()>budget ||
            format.channelCount()<1 || format.channelCount()>2 || format.sampleRate()<8000 ||
            format.sampleRate()>192000 || !format.bytesPerSample()) return fail();
        if (!channels) {
            channels=format.channelCount();
            rate=format.sampleRate();
        }
        if (channels!=format.channelCount() || rate!=format.sampleRate()) return fail();
        QByteArray pcm(buffer.sampleCount()*2,Qt::Uninitialized);
        for (int i=0;i<buffer.sampleCount();++i) {
            const auto sample=format.normalizedSampleValue(
                buffer.constData<char>() + i*format.bytesPerSample());
            if (!std::isfinite(sample)) return fail();
            qToLittleEndian<qint16>(qint16(qBound(-32768,qRound(32768.0*qBound(-1.f,sample,1.f)),32767)),
                                   pcm.data()+i*2);
        }
        if (output.write(pcm)!=pcm.size()) return fail();
        timeout.start();
    });
    if (decoder.isSupported() && output.write(QByteArray(44,0))==44) {
        decoder.setSourceDevice(&input);
        QTimer::singleShot(0,&decoder,&QAudioDecoder::start);
        timeout.start();
        loop.exec();
        decoder.disconnect(&loop);
        decoder.stop();
    }
    const auto size = output.pos();
    if (!rejected && complete && channels && size>44 && size<=budget && output.seek(0)) {
        QDataStream header(&output);
        header.setByteOrder(QDataStream::LittleEndian);
        header.writeRawData("RIFF",4);
        header << quint32(size-8);
        header.writeRawData("WAVEfmt ",8);
        header << quint32(16) << quint16(1) << quint16(channels) << quint32(rate)
               << quint32(rate*channels*2) << quint16(channels*2) << quint16(16);
        header.writeRawData("data",4);
        header << quint32(size-44);
        if (header.status()==QDataStream::Ok && output.flush()) return true;
    }
    output.remove();
    return false;
}

bool exportWave(const QString &source,const QString &destination,qint64 budget)
{
    if (budget<=44 || QFileInfo(source).isSymLink() || !QFileInfo(source).isFile()) return false;
    // A nested decoder event loop must never dispatch session or grant changes
    // while the publisher is building its approved snapshot.
    bool result=false;
    auto *job=QThread::create([&]{ result=convert(source,destination,qMin<qint64>(budget,1073741824)); });
    job->start(QThread::LowPriority);
    while (!job->wait(100)) {
        if (QThread::currentThread()->isInterruptionRequested()) job->requestInterruption();
    }
    delete job;
    return result;
}
}
