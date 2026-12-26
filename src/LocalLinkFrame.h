#pragma once
#include <QByteArray>
#include <QByteArrayView>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringConverter>
#include <QtEndian>

namespace younglion::link {
inline bool validSize(quint8 kind, quint32 size)
{
    return size && ((kind == 1 && size <= 65536) || (kind == 2 && size <= 262144));
}

inline bool validControl(const QByteArray &bytes)
{
    if (!QByteArrayView(bytes).isValidUtf8()) return false;
    int depth = 0;
    bool quoted = false, escaped = false;
    for (const char c : bytes) {
        if (escaped) { escaped = false; continue; }
        if (quoted && c == '\\') { escaped = true; continue; }
        if (c == '"') { quoted = !quoted; continue; }
        if (quoted) continue;
        if ((c == '[' || c == '{') && ++depth > 8) return false;
        if ((c == ']' || c == '}') && --depth < 0) return false;
    }
    return !quoted && !depth && QJsonDocument::fromJson(bytes).isObject();
}

inline QByteArray encode(quint8 kind, const QByteArray &bytes)
{
    if (bytes.size() > 262144 || !validSize(kind, quint32(bytes.size())) ||
        (kind == 1 && !validControl(bytes))) return {};
    QByteArray frame(5, '\0');
    qToBigEndian<quint32>(quint32(bytes.size()) + 1, frame.data());
    frame[4] = char(kind);
    return frame.append(bytes);
}

// A reader handles one frame. Consume only the bytes needed, leaving any
// coalesced next frame in the caller's bounded socket buffer.
class FrameReader {
public:
    bool ready() const { return m_ready; }
    bool failed() const { return m_failed; }
    quint8 kind() const { return m_kind; }
    const QByteArray &payload() const { return m_body; }

    void consume(QByteArrayView &input)
    {
        if (m_failed || m_ready) return;
        if (m_header.size() < 5) {
            take(m_header, 5, input);
            if (m_header.size() < 5) return;
            const auto size = qFromBigEndian<quint32>(m_header.constData());
            m_kind = quint8(m_header.at(4));
            if (size < 2 || !validSize(m_kind, size - 1)) {
                m_failed = true;
                return;
            }
            m_expected = size - 1;
        }
        take(m_body, m_expected, input);
        if (m_body.size() != m_expected) return;
        m_failed = m_kind == 1 && !validControl(m_body);
        m_ready = !m_failed;
    }

private:
    static void take(QByteArray &out, qsizetype total, QByteArrayView &input)
    {
        const auto n = qMin(total - out.size(), input.size());
        out.append(input.first(n));
        input = input.sliced(n);
    }

    QByteArray m_header, m_body;
    qsizetype m_expected = 0;
    quint8 m_kind = 0;
    bool m_ready = false, m_failed = false;
};
}
