#pragma once
#include <QAbstractListModel>
#include <QVariantList>
#include <QVariantMap>
#include <QCache>
#include <QSet>
#include <QUrl>
#include <functional>
#include <algorithm>

// Shared by the queue, library, and selected playlist. Only visible delegates
// request individual rows; compatibility snapshots remain available to plugins.
class TrackListModel final : public QAbstractListModel {
public:
    enum Role { TrackDataRole = Qt::UserRole + 1, TitleRole, UrlRole };
    explicit TrackListModel(QObject *parent = nullptr) : QAbstractListModel(parent) {}
    int rowCount(const QModelIndex &parent = {}) const override {
        return parent.isValid() ? 0 : int(rows.size());
    }
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override {
        if (!index.isValid() || index.column() != 0 || index.row() < 0 || index.row() >= rows.size())
            return {};
        const auto &row = rows.at(index.row());
        if (role == TrackDataRole) return row;
        const auto map = row.toMap();
        if (role == TitleRole || role == Qt::DisplayRole) return map.value("title");
        if (role == UrlRole) return map.value("url");
        return {};
    }
    QHash<int,QByteArray> roleNames() const override {
        return {{TrackDataRole,"trackData"},{TitleRole,"trackTitle"},{UrlRole,"trackUrl"}};
    }
    void setRows(QVariantList next) {
        const int oldSize = rowCount(), newSize = int(next.size());
        int prefix = 0;
        while (prefix < oldSize && prefix < newSize && rows.at(prefix) == next.at(prefix)) ++prefix;
        if (prefix == oldSize && prefix == newSize) return;
        int suffix = 0;
        while (suffix < oldSize-prefix && suffix < newSize-prefix &&
               rows.at(oldSize-1-suffix) == next.at(newSize-1-suffix)) ++suffix;
        const int removed = oldSize-prefix-suffix, inserted = newSize-prefix-suffix;
        if (removed == 0 && inserted > 0) {
            beginInsertRows({}, prefix, prefix+inserted-1);
            rows = std::move(next);
            endInsertRows();
        } else if (inserted == 0 && removed > 0) {
            beginRemoveRows({}, prefix, prefix+removed-1);
            rows = std::move(next);
            endRemoveRows();
        } else if (oldSize == newSize) {
            rows = std::move(next);
            emit dataChanged(index(prefix,0), index(newSize-suffix-1,0));
        } else {
            beginResetModel();
            rows = std::move(next);
            endResetModel();
        }
    }
private:
    QVariantList rows;
};

// Queue URLs are implicitly shared; labels and row maps are created only
// when a delegate requests data, rather than once per track on every edit.
class QueueTrackModel final : public QAbstractListModel {
public:
    using Label = std::function<QString(const QUrl &)>;
    enum { GroupRole = TrackListModel::UrlRole + 1 };
    explicit QueueTrackModel(QObject *parent = nullptr) : QAbstractListModel(parent) {}
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : int(urls.size()); }
    QHash<int,QByteArray> roleNames() const override {
        return {{TrackListModel::TrackDataRole,"trackData"},{TrackListModel::TitleRole,"trackTitle"},{TrackListModel::UrlRole,"trackUrl"},{GroupRole,"queueGroup"}};
    }
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override {
        if (!index.isValid() || index.column() != 0 || index.row() < 0 || index.row() >= urls.size()) return {};
        const auto &url = urls.at(index.row());
        if (role == GroupRole) {
            const int group = groupIndex(index.row());
            return group < 0 ? QString() : QString::number(group) + "|" + groupNames.at(group);
        }
        if (role == TrackListModel::UrlRole) return url;
        if (role == TrackListModel::TitleRole || role == Qt::DisplayRole) return label ? label(url) : url.fileName();
        if (role == TrackListModel::TrackDataRole)
            return QVariantMap{{"url",url},{"title",label ? label(url) : url.fileName()},
                               {"playbackFailed", failed.contains(ids.value(index.row()))}};
        return {};
    }
    bool hasOccurrences(const QList<quint64> &current) const { return ids.isSharedWith(current); }
    int groupIndex(int row) const {
        if (row < 0 || row >= rowCount()) return -1;
        const auto it = std::upper_bound(groupEnds.cbegin(), groupEnds.cend(), row);
        const auto group = it - groupEnds.cbegin();
        return group < groupNames.size() ? int(group) : -1;
    }
    void setLabel(Label source) { label = std::move(source); }
    void refreshLabels() { if (rowCount() > 0) emit dataChanged(index(0,0), index(rowCount()-1,0), {TrackListModel::TitleRole, TrackListModel::TrackDataRole, Qt::DisplayRole}); }
    void setFailed(int row, quint64 id, bool value) {
        if (!id || failed.contains(id) == value) return;
        if (value) failed.insert(id);
        else failed.remove(id);
        // A pending model update will publish the marker with the new row.
        if (ids.value(row) == id)
            emit dataChanged(index(row,0), index(row,0), {TrackListModel::TrackDataRole});
    }
    void setUrls(const QList<QUrl> &next, const QList<quint64> &nextIds = {},
                 const QStringList &names = {}, const QList<int> &ends = {}) {
        const bool groupsChanged = names != groupNames || ends != groupEnds;
        const int oldSize = rowCount(), newSize = int(next.size());
        // A move or replacement can change the occurrence without changing its URL.
        const auto same = [&](int a, int b) {
            return urls.at(a) == next.at(b) && ids.value(a) == nextIds.value(b);
        };
        const auto update = [&] {
            // Observers can read section membership as soon as a row change ends.
            groupNames = names;
            groupEnds = ends;
            urls = next;
            ids = nextIds;
            if (failed.isEmpty()) return;
            QSet<quint64> retained;
            for (const auto id : nextIds)
                if (failed.contains(id)) retained.insert(id);
            failed = std::move(retained);
        };
        int prefix = 0;
        while (prefix < oldSize && prefix < newSize && same(prefix, prefix)) ++prefix;
        if (prefix == oldSize && prefix == newSize) {
            // An empty group can move without changing the occurrence order.
            ids = nextIds;
            if (!groupsChanged) return;
            groupNames = names;
            groupEnds = ends;
            if (newSize) emit dataChanged(index(0,0), index(newSize-1,0), {GroupRole});
            return;
        }
        int suffix = 0;
        while (suffix < oldSize-prefix && suffix < newSize-prefix &&
               same(oldSize-1-suffix, newSize-1-suffix)) ++suffix;
        const int removed = oldSize-prefix-suffix, inserted = newSize-prefix-suffix;
        if (removed == 0 && inserted > 0) {
            beginInsertRows({},prefix,prefix+inserted-1); update(); endInsertRows();
        } else if (inserted == 0 && removed > 0) {
            beginRemoveRows({},prefix,prefix+removed-1); update(); endRemoveRows();
        } else if (oldSize == newSize) {
            update();
            if (groupsChanged) prefix = suffix = 0;
            emit dataChanged(index(prefix,0), index(newSize-suffix-1,0));
            return;
        } else {
            beginResetModel(); update(); endResetModel();
            return;
        }
        if (groupsChanged && newSize)
            emit dataChanged(index(0,0), index(newSize-1,0), {GroupRole});
    }
private:
    QList<QUrl> urls;
    QList<quint64> ids;
    QSet<quint64> failed;
    QStringList groupNames;
    QList<int> groupEnds;
    Label label;
};

// Presents the full logical row count, but queries only pages requested by
// views. Jumping to row 90,000 does not materialize rows 0..89,999.
class PagedTrackModel final : public QAbstractListModel {
public:
    using FetchPage = std::function<QVariantList(int,int)>;
    static constexpr int pageSize = 128;
    static constexpr int cachedPages = 16;
    explicit PagedTrackModel(QObject *parent = nullptr) : QAbstractListModel(parent), cache(cachedPages) {}
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : count; }
    QHash<int,QByteArray> roleNames() const override {
        return {{TrackListModel::TrackDataRole,"trackData"},{TrackListModel::TitleRole,"trackTitle"},{TrackListModel::UrlRole,"trackUrl"}};
    }
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override {
        if (!index.isValid() || index.column() != 0 || index.row() < 0 || index.row() >= count || !fetch)
            return {};
        const int first = (index.row()/pageSize)*pageSize;
        auto *page = cache.object(first);
        if (!page) {
            auto rows = fetch(first,pageSize);
            if (rows.isEmpty()) return {};
            cache.insert(first,new QVariantList(std::move(rows)));
            page = cache.object(first);
        }
        const int offset = index.row()-first;
        if (!page || offset >= page->size()) return {};
        const auto &row = page->at(offset);
        if (role == TrackListModel::TrackDataRole) return row;
        const auto map = row.toMap();
        if (role == TrackListModel::TitleRole || role == Qt::DisplayRole) return map.value("title");
        if (role == TrackListModel::UrlRole) return map.value("url");
        return {};
    }
    void setSource(int size, FetchPage source) {
        beginResetModel();
        cache.clear();
        count = qMax(0,size);
        fetch = std::move(source);
        endResetModel();
    }
private:
    int count = 0;
    FetchPage fetch;
    mutable QCache<int,QVariantList> cache;
};
