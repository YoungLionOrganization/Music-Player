#pragma once

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QUrl>
#include <algorithm>

namespace younglion {

struct QueueGroup { QString playlist; int count = 0; };

namespace checkpoint {

inline bool sessionOnly(const QUrl &url)
{
    // A signed URL can use an arbitrary parameter name. Never try to turn
    // it into another playable URL by deleting individual components.
    return !url.userInfo().isEmpty() || url.hasQuery() || url.hasFragment();
}

inline QVariantMap read(const QSettings &settings)
{
    if (!settings.contains("queueCheckpoint"))
        return {{"queue", settings.value("queue")}, {"queueGroups", settings.value("queueGroups")},
                {"index", settings.value("index", -1)}, {"position", settings.value("position", 0)}};

    // Never splice legacy keys into an incomplete or newer checkpoint.
    const auto state = settings.value("queueCheckpoint").toMap();
    bool validIndex = false, validOffset = false;
    const int index = state.value("index").toInt(&validIndex);
    const auto offset = state.value("position").toLongLong(&validOffset);
    if (state.value("version").toInt() != 1 || !validIndex || !validOffset || offset < 0)
        return {};
    const auto rows = QJsonDocument::fromJson(state.value("rows").toByteArray()).object();
    if (!rows.value("queue").isArray() || !rows.value("queueGroups").isArray()) return {};
    const auto encoded = rows.value("queue").toArray();
    if (encoded.isEmpty() ? index != -1 || offset != 0 : index < 0 || index >= encoded.size())
        return {};
    QStringList urls;
    urls.reserve(encoded.size());
    for (const auto &url : encoded) {
        if (!url.isString()) return {};
        urls.append(url.toString());
    }
    return {{"queue", urls}, {"queueGroups", rows.value("queueGroups").toVariant()},
            {"index", index}, {"position", offset}};
}

inline void write(QSettings &settings, const QList<QUrl> &queue, const QList<QueueGroup> &groups,
                  const QList<int> &omitted, bool dirty, int index, qint64 offset)
{
    auto state = settings.value("queueCheckpoint").toMap();
    if (state.value("version").toInt() > 1) return;
    if (dirty || state.isEmpty()) {
        QStringList urls;
        QVariantList rows;
        urls.reserve(queue.size() - omitted.size());
        rows.reserve(groups.size());
        int row = 0;
        auto skip = omitted.cbegin();
        for (const auto &group : groups) {
            const int start = int(urls.size());
            for (int n = 0; n < group.count; ++n, ++row) {
                if (skip != omitted.cend() && *skip == row) ++skip;
                else urls.append(queue.at(row).toString(QUrl::FullyEncoded));
            }
            const int kept = int(urls.size()) - start;
            // Re-linking a filtered playlist would reintroduce omitted rows.
            const QString link = kept == group.count ? group.playlist : QString();
            if (kept || !link.isEmpty())
                rows.append(QVariantMap{{"playlist", link}, {"count", kept}});
        }
        // Keep the large part as shared UTF-8 bytes. Position updates reuse
        // it without re-encoding URLs or storing a second UTF-16 list.
        const QJsonObject payload{{"queue", QJsonArray::fromStringList(urls)},
                                  {"queueGroups", QJsonArray::fromVariantList(rows)}};
        state = {{"version", 1}, {"rows", QJsonDocument(payload).toJson(QJsonDocument::Compact)}};
        settings.setValue("queue", urls);
        settings.setValue("queueGroups", rows);
    }

    const auto next = std::lower_bound(omitted.cbegin(), omitted.cend(), index);
    const int last = int(queue.size() - omitted.size()) - 1;
    const int selected = qMin(last, index - int(next - omitted.cbegin()));
    if (selected < 0 || (next != omitted.cend() && *next == index)) offset = 0;
    settings.setValue("index", selected);
    settings.setValue("position", offset);
    state.insert("index", selected);
    state.insert("position", offset);
    // Older clients still read the four mirrors. Commit one authoritative
    // value last, with QSettings atomic sync enabled on file backends.
    settings.setValue("queueCheckpoint", state);
}

} // namespace checkpoint
} // namespace younglion
