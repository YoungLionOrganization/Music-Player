#pragma once

#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QVariantMap>
#include <QUrl>
#include <algorithm>

namespace younglion {
inline QByteArray readCompanion(const QFileInfo &info)
{
    constexpr int limit = 128 * 1024;
    if (info.isSymLink() || !info.isFile() || info.size() > limit) return {};
    QFile file(info.absoluteFilePath());
    if (!file.open(QIODevice::ReadOnly)) return {};
    const auto bytes = file.read(limit + 1);
    if (bytes.size() > limit || bytes.contains(char(0)) || !bytes.isValidUtf8()) return {};
    return bytes;
}

inline QVariantList lyricCues(const QString &lyrics, qint64 duration)
{
    static const QRegularExpression stamp(R"(\[(\d{1,3}):([0-5]\d)(?:\.(\d{1,3}))?\])");
    static const QRegularExpression adjustment(R"(^\[offset:([+-]?\d{1,6})\]$)");
    int offset = 0;
    QVariantList cues;
    for (const auto &line : lyrics.split('\n')) {
        const auto adjust = adjustment.match(line.trimmed());
        if (adjust.hasMatch()) {
            offset = adjust.captured(1).toInt();
            continue;
        }
        qsizetype pos = 0;
        QList<int> times;
        while (pos < line.size() && line.at(pos) == '[') {
            auto match = stamp.match(line, pos, QRegularExpression::NormalMatch,
                                     QRegularExpression::AnchorAtOffsetMatchOption);
            if (!match.hasMatch()) break;
            if (times.size() >= 16 || cues.size() + times.size() >= 2048) return {};
            times.append((match.captured(1).toInt() * 60 + match.captured(2).toInt()) * 1000
                         + match.captured(3).leftJustified(3, '0').toInt());
            pos = match.capturedEnd();
        }
        const auto text = line.mid(pos).trimmed();
        for (int time : times)
            cues.append(QVariantMap{{"ms", time}, {"text", text}});
    }
    for (auto &cue : cues) {
        auto row = cue.toMap();
        const int ms = row.value("ms").toInt() + offset;
        if (ms < 0 || (duration > 0 && ms > duration)) return {};
        row.insert("ms", ms);
        cue = row;
    }
    std::stable_sort(cues.begin(), cues.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value("ms").toInt() < b.toMap().value("ms").toInt();
    });
    return cues;
}

// Only a user-supplied, versioned public companion is eligible. Never copy
// arbitrary Studio job records or interpret metadata as paths, URLs or markup.
inline void addLocalDetails(const QUrl &url, QVariantMap &fields)
{
    if (!url.isLocalFile()) return;
    const QFileInfo audio(url.toLocalFile());
    if (!audio.isFile() || audio.isSymLink()) return;
    fields.insert("bytes", audio.size());
    const auto base = audio.absolutePath() + "/" + audio.completeBaseName();
    auto lyrics = QString::fromUtf8(readCompanion(QFileInfo(base + ".lrc")));
    const auto doc = QJsonDocument::fromJson(readCompanion(QFileInfo(audio.absoluteFilePath() + ".younglion.json")));
    const auto data = doc.object();
    if (data.value("version").toInt() == 1) {
        for (const auto &key : {"origin", "generation", "copyright", "composer", "genre"}) {
            const auto text = data.value(key).toString().trimmed();
            if (!text.isEmpty() && text.size() <= 512) fields.insert(key, text);
        }
        const int disc = data.value("disc").toInt();
        if (disc > 0 && disc <= 999) fields.insert("disc", disc);
        if (lyrics.isEmpty()) lyrics = data.value("lyrics").toString();
        const auto custom = data.value("custom").toObject();
        QVariantMap extra;
        for (auto it = custom.begin(); it != custom.end() && extra.size() < 16; ++it) {
            const auto value = it.value().toString();
            if (!it.key().isEmpty() && it.key().size() <= 64 && !value.isEmpty() && value.size() <= 512)
                extra.insert(it.key(), value);
        }
        if (!extra.isEmpty()) fields.insert("custom", extra);
    }
    fields.insert("lyrics", lyrics);
    if (!lyrics.isEmpty()) fields.insert("timedLyrics", lyricCues(lyrics, fields.value("duration").toLongLong()));
}
}
