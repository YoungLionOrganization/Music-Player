#pragma once
#include <QFile>
#include <QLockFile>
#include <memory>

namespace younglion::link {
struct MediaId {
    QString hash;
    qint64 size = 0;
    bool valid() const;
};

MediaId describe(const QString &path);
class MediaStage {
public:
    explicit MediaStage(const QString &root) : directory(root) {}
    bool begin(const MediaId &id, qint64 budget);
    qint64 offset() const { return reused ? media.size : file.isOpen() ? file.pos() : -1; }
    bool append(qint64 offset, const QByteArray &bytes);
    QString finish();
    void close();
private:
    QString directory, target;
    MediaId media;
    std::unique_ptr<QLockFile> lock;
    QFile file;
    bool reused = false;
};
}
