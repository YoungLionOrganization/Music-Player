#pragma once
#include <QAbstractListModel>
#include <QVariantList>
#include <QVariantMap>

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
