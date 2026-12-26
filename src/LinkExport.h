#pragma once
#include <QString>

namespace younglion::link {
// Worker-only conversion. The output must be a fresh private staging path.
bool exportWave(const QString &source, const QString &destination, qint64 budget);
}
