#pragma once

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
    const auto urls = state.value("queue");
    if (state.value("version").toInt() != 1 || !validIndex || !validOffset || offset < 0 ||
        !urls.canConvert<QStringList>() || !state.value("queueGroups").canConvert<QVariantList>())
        return {};
    const auto count = urls.toStringList().size();
    if (count ? index < 0 || index >= count : index != -1 || offset != 0) return {};
    return state;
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
        state = {{"version", 1}, {"queue", urls}, {"queueGroups", rows}};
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
