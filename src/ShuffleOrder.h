#pragma once

#include <QList>
#include <QRandomGenerator>
#include <QSet>
#include <algorithm>

namespace younglion {
// Queue occurrences have session-local IDs. Preload may inspect the next
// occurrence repeatedly, but only an actual selection commits navigation.
class ShuffleOrder
{
public:
    using Id = quint64;
    explicit ShuffleOrder(quint32 seed = QRandomGenerator::global()->generate()) : random(seed) {}

    void reset(const QList<Id> &ids, Id current)
    {
        history.clear();
        wrapId = 0;
        cursor = -1;
        remaining = ids;
        std::shuffle(remaining.begin(), remaining.end(), random);
        if (current) visit(current);
    }

    void append(Id id)
    {
        remaining.append(id);
        remaining.swapItemsAt(remaining.size() - 1, random.bounded(int(remaining.size())));
    }

    void reconcile(const QList<Id> &before, const QList<Id> &after)
    {
        const QSet<Id> live(after.cbegin(), after.cend());
        const QSet<Id> old(before.cbegin(), before.cend());
        remaining.removeIf([&](Id id) { return !live.contains(id); });
        // Removing B from A, B, A joins two visits to the same occurrence.
        // Keep one stop, on the forward side if B itself was selected.
        const bool removedCurrent = !live.contains(current());
        int kept = 0, newCursor = -1;
        for (int i = 0; i < history.size(); ++i) {
            const Id id = history.at(i);
            if (!live.contains(id)) continue;
            if (!kept || history.at(kept - 1) != id) history[kept++] = id;
            if (i <= cursor) newCursor = kept - 1;
            else if (removedCurrent && newCursor == kept - 1) --newCursor;
        }
        history.resize(kept);
        cursor = newCursor;
        for (Id id : after)
            if (!old.contains(id)) append(id);
    }

    Id current() const { return history.value(cursor); }
    Id previous() const { return history.value(cursor - 1); }

    Id next(Id pending = 0) const
    {
        for (int i = cursor + 1; i < history.size(); ++i)
            if (history[i] != pending) return history[i];
        for (auto it = remaining.crbegin(); it != remaining.crend(); ++it)
            if (*it != pending) return *it;
        return 0;
    }

    Id wrap(const QList<Id> &ids, Id current)
    {
        if (ids.isEmpty()) return 0;
        if (ids.size() == 1) return ids.first();
        // Keep a speculative repeat-all target stable through a failed preload.
        if (wrapId == current || !ids.contains(wrapId)) {
            const int index = random.bounded(int(ids.size()) - 1);
            wrapId = ids[index] == current ? ids.last() : ids[index];
        }
        return wrapId;
    }

    void visit(Id id, bool backward = false)
    {
        if (!id || history.value(cursor) == id) return;
        if (backward && previous() == id) {
            --cursor;
            return;
        }
        if (history.value(cursor + 1) == id) {
            ++cursor;
            return;
        }
        history.resize(cursor + 1);
        history.append(id);
        if (history.size() > 1024) history.removeFirst();
        cursor = int(history.size()) - 1;
        if (!remaining.isEmpty() && remaining.last() == id) remaining.removeLast();
        else remaining.removeOne(id);
    }

    void select(const QList<Id> &ids, Id id, bool backward)
    {
        if (id == wrapId && !next() && !backward && history.value(cursor) != id) {
            remaining = ids;
            std::shuffle(remaining.begin(), remaining.end(), random);
        }
        wrapId = 0;
        visit(id, backward);
    }

private:
    QRandomGenerator random;
    QList<Id> remaining, history;
    int cursor = -1;
    Id wrapId = 0;
};
}
