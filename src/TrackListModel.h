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
            const auto it = std::upper_bound(groupEnds.cbegin(),groupEnds.cend(),index.row());
            const auto group = it - groupEnds.cbegin();
            return group < groupKeys.size() ? groupKeys.at(group) : QString();
        }
        if (role == TrackListModel::UrlRole) return url;
        if (role == TrackListModel::TitleRole || role == Qt::DisplayRole) return label ? label(url) : url.fileName();
        if (role == TrackListModel::TrackDataRole)
            return QVariantMap{{"url",url},{"title",label ? label(url) : url.fileName()},
                               {"playbackFailed",failedSources.contains(url)}};
        return {};
    }
    void setPlaybackFailed(const QUrl &url, bool failed) {
        if (failedSources.contains(url) == failed) return;
        if (failed) failedSources.insert(url);
        else failedSources.remove(url);
        for (auto row = urls.indexOf(url); row >= 0; row = urls.indexOf(url, row + 1))
            emit dataChanged(index(int(row),0), index(int(row),0), {TrackListModel::TrackDataRole});
    }
    void setLabel(Label source) { label = std::move(source); }
    void refreshLabels() { if (rowCount() > 0) emit dataChanged(index(0,0), index(rowCount()-1,0), {TrackListModel::TitleRole, TrackListModel::TrackDataRole, Qt::DisplayRole}); }
    void setGroups(const QStringList &keys, const QList<int> &ends) {
        if (keys == groupKeys && ends == groupEnds) return;
        groupKeys = keys;
        groupEnds = ends;
        if (rowCount() > 0) emit dataChanged(index(0,0),index(rowCount()-1,0),{GroupRole});
    }
    void setUrls(const QList<QUrl> &next) {
        const int oldSize = rowCount(), newSize = int(next.size());
        int prefix = 0;
        while (prefix < oldSize && prefix < newSize && urls.at(prefix) == next.at(prefix)) ++prefix;
        if (prefix == oldSize && prefix == newSize) return;
        if (!failedSources.isEmpty()) {
            QSet<QUrl> retained;
            for (const auto &url : next)
                if (failedSources.contains(url)) retained.insert(url);
            failedSources.swap(retained);
        }
        int suffix = 0;
        while (suffix < oldSize-prefix && suffix < newSize-prefix &&
               urls.at(oldSize-1-suffix) == next.at(newSize-1-suffix)) ++suffix;
        const int removed = oldSize-prefix-suffix, inserted = newSize-prefix-suffix;
        if (removed == 0 && inserted > 0) {
            beginInsertRows({},prefix,prefix+inserted-1); urls = next; endInsertRows();
        } else if (inserted == 0 && removed > 0) {
            beginRemoveRows({},prefix,prefix+removed-1); urls = next; endRemoveRows();
        } else if (oldSize == newSize) {
            urls = next; emit dataChanged(index(prefix,0),index(newSize-suffix-1,0));
        } else {
            beginResetModel(); urls = next; endResetModel();
        }
    }
private:
    QList<QUrl> urls;
    QSet<QUrl> failedSources;
    QStringList groupKeys;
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
