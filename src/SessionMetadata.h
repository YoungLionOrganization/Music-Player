#pragma once
#include <QImage>
#include <QMediaMetaData>
#include <QVariantMap>

namespace younglion {
struct SessionMetadata {
    QString artist, album;
    QImage artwork;
};
inline SessionMetadata sessionMetadata(const QMediaMetaData &tags, const QVariantMap &summary)
{
    auto artist = tags.stringValue(QMediaMetaData::ContributingArtist);
    auto album = tags.stringValue(QMediaMetaData::AlbumTitle);
    if (artist.isEmpty()) artist = summary.value("artist").toString();
    if (album.isEmpty()) album = summary.value("album").toString();
    auto image = tags.value(QMediaMetaData::CoverArtImage).value<QImage>();
    if (image.isNull()) image = tags.value(QMediaMetaData::ThumbnailImage).value<QImage>();
    if (image.width() > 256 || image.height() > 256)
        image = image.scaled(256, 256, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    image = image.convertToFormat(QImage::Format_ARGB32);
    if (image.bytesPerLine() != 4 * image.width()) image = image.copy();
    return {artist.left(512), album.left(512), image};
}
}
