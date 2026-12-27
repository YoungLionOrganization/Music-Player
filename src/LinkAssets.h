#pragma once
#include "ArtworkCache.h"
#include "DetailFields.h"
#include <QBuffer>
#include <QImageReader>
#include <QJsonObject>

namespace younglion::link {
inline constexpr int coverGrant = 1, lyricsGrant = 2;
inline int grantFor(const QString &type)
{
    return type=="cover" ? coverGrant : type=="lyrics" ? lyricsGrant : 0;
}
inline QString digest(const QByteArray &data)
{
    return QString::fromLatin1(QCryptographicHash::hash(data,QCryptographicHash::Sha256).toHex());
}
inline bool validDigest(const QString &hash)
{
    return hash.size()==64 && QByteArray::fromHex(hash.toLatin1()).toHex()==hash.toLatin1();
}
inline QImage boundedCover(QByteArray data,int edge)
{
    QBuffer buffer(&data);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer,"jpg");
    reader.setAutoDetectImageFormat(false);
    const auto size=reader.size();
    if (!size.isValid() || size.width()>edge || size.height()>edge) return {};
    if (edge>384 && qMax(size.width(),size.height())>384)
        reader.setScaledSize(size.scaled(384,384,Qt::KeepAspectRatio));
    return reader.read();
}
inline bool validAsset(const QByteArray &data,const QString &type)
{
    if (data.isEmpty() || data.size()>131072) return false;
    if (type=="lyrics") return data.isValidUtf8() && !data.contains(char(0));
    return type=="cover" && !boundedCover(data,384).isNull();
}
inline QByteArray publicAsset(const QUrl &url,const QString &type)
{
    if (type=="lyrics") {
        QVariantMap fields;
        addLocalDetails(url,fields);
        const auto data=fields.value("lyrics").toString().toUtf8();
        return validAsset(data,type) ? data : QByteArray{};
    }
    if (type!="cover") return {};
    auto path=ArtworkCache::lookup(url).toLocalFile();
    if (path.isEmpty() && url.isLocalFile()) path=url.toLocalFile()+".cover.jpg";
    if (path.isEmpty()) return {};
    QFile file(path);
    const QFileInfo info(file);
    if (!info.isFile() || info.isSymLink() || info.size()>2097152 || !file.open(QIODevice::ReadOnly)) return {};
    const auto image=boundedCover(file.read(2097152),2048);
    if (image.isNull()) return {};
    // Copy pixels only. Exclude EXIF, comments, and other container text.
    QImage pixels(image.size(),QImage::Format_RGB32);
    if (pixels.isNull()) return {};
    const auto rgb=image.convertToFormat(QImage::Format_RGB32);
    if (rgb.isNull()) return {};
    for (int y=0;y<pixels.height();++y)
        std::copy_n(rgb.constScanLine(y),pixels.width()*4,pixels.scanLine(y));
    QByteArray data;
    QBuffer output(&data);
    if (!output.open(QIODevice::WriteOnly) || !pixels.save(&output,"JPEG",82) || data.size()>131072) return {};
    return data;
}
inline QString assetPath(const QString &root,const QString &hash)
{
    return root+"/LinkAssets/"+hash;
}
inline QByteArray readAsset(const QString &root,const QString &hash,const QString &type)
{
    if (!validDigest(hash)) return {};
    QFile file(assetPath(root,hash));
    if (QFileInfo(file).isSymLink() || !file.open(QIODevice::ReadOnly)) return {};
    const auto data=file.read(131073);
    if (digest(data)!=hash || !validAsset(data,type)) return {};
    return data;
}
inline bool saveAsset(const QString &root,const QString &hash,const QString &type,const QByteArray &data)
{
    if (!validAsset(data,type) || digest(data)!=hash || !QDir().mkpath(root+"/LinkAssets") ||
        QFileInfo(root+"/LinkAssets").isSymLink()) return false;
    QSaveFile file(assetPath(root,hash));
    if (QFileInfo(file.fileName()).isSymLink()) return false;
    return file.open(QIODevice::WriteOnly) && file.write(data)==data.size() && file.commit();
}
}
