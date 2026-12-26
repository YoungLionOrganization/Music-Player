#include "LinkMedia.h"
#include <QCryptographicHash>
#include <QDir>
#include <QStorageInfo>
#include <QtEndian>
#ifdef Q_OS_UNIX
#include <sys/stat.h>
#endif

namespace younglion::link {
constexpr qint64 maxAsset = 1024LL*1024*1024;

bool MediaId::valid() const
{
    return size > 44 && size <= maxAsset && hash.size() == 64 &&
        QByteArray::fromHex(hash.toLatin1()).toHex() == hash.toLatin1();
}

// Only canonical PCM is approved without a separate embedded-field review.
// Reject ancillary chunks even after data. A filename is never a format check.
static bool plainWave(QFile &file)
{
    const auto data = file.peek(44);
    if (data.size() != 44 || !data.startsWith("RIFF") || data.mid(8,8) != "WAVEfmt " ||
        data.mid(36,4) != "data") return false;
    auto word = [&](int i){return qFromLittleEndian<quint16>(data.constData()+i);};
    auto number = [&](int i){return qFromLittleEndian<quint32>(data.constData()+i);};
    const int channels = word(22), bits = word(34);
    const auto rate = number(24);
    const unsigned stride = channels * bits / 8;
    return number(4) == file.size()-8 && number(16) == 16 && word(20) == 1 &&
        (channels == 1 || channels == 2) && (bits == 8 || bits == 16 || bits == 24 || bits == 32) &&
        rate >= 8000 && rate <= 192000 && number(28) == rate * stride && word(32) == stride &&
        number(40) == file.size()-44 && number(40) % stride == 0;
}

MediaId describe(const QString &path)
{
    QFile file(path);
    const QFileInfo info(path);
    if (!info.isFile() || info.isSymLink() || info.size() <= 44 || info.size() > maxAsset ||
        !file.open(QIODevice::ReadOnly) || !plainWave(file)) return {};
    QCryptographicHash digest(QCryptographicHash::Sha256);
    if (!digest.addData(&file) || file.pos() != info.size()) return {};
    return {QString::fromLatin1(digest.result().toHex()), info.size()};
}

void MediaStage::close()
{
    file.close();
    reused = false;
    lock.reset();
    media = {};
}

bool MediaStage::begin(const MediaId &id, qint64 budget)
{
    close();
    QDir root(directory);
    if (!id.valid() || !root.isAbsolute() || QFileInfo(directory).isSymLink() ||
        !root.mkpath(".") || root.canonicalPath().isEmpty()) return false;
    target = root.filePath(id.hash + ".wav");
    lock = std::make_unique<QLockFile>(target + ".lock");
    if (!lock->tryLock()) return false;
    media = id;
    if (QFileInfo(target).isSymLink()) return false;
    if (QFileInfo::exists(target)) {
        const auto existing = describe(target);
        reused = existing.size == id.size && existing.hash == id.hash;
        return reused;
    }
    file.setFileName(target + ".part");
    const QFileInfo part(file);
    if (part.isSymLink() || (part.exists() && !part.isFile()) ||
        id.size > budget || part.size() > id.size) return false;
    const QStorageInfo storage(directory);
    if (!storage.isReady() || storage.bytesAvailable() < id.size - part.size() + 16777216) return false;
    if (!file.open(QIODevice::ReadWrite | (part.exists() ? QIODevice::ExistingOnly : QIODevice::NewOnly)))
        return false;
#ifdef Q_OS_UNIX
    struct stat st{};
    if (fstat(file.handle(), &st) || !S_ISREG(st.st_mode) || st.st_nlink != 1) {
        close();
        return false;
    }
#endif
    return file.seek(file.size());
}

bool MediaStage::append(qint64 position, const QByteArray &bytes)
{
    if (!file.isOpen() || position != offset() || bytes.isEmpty() || bytes.size() > 262144 ||
        bytes.size() > media.size-position) return false;
    return file.write(bytes) == bytes.size() && file.flush();
}

QString MediaStage::finish()
{
    if (offset() != media.size) return {};
    if (!reused) {
        file.close();
        const auto id = describe(file.fileName());
        if (id.size != media.size || id.hash != media.hash) {
            file.remove();
            close();
            return {};
        }
        if (!file.rename(target)) return {};
    }
    close();
    return target;
}
}
