#pragma once
#include <QFile>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QTranslator>

// Loads embedded JSON translation catalogs for all application contexts.
// Supported preferences: "system", "en", "az", "tr", "ru", "de".
class AppLocale final : public QTranslator {
public:
    static QString normalizePreference(const QString &code)
    {
        const QString normalized = code.trimmed().toLower();
        if (normalized == QLatin1String("en") || normalized == QLatin1String("az")
            || normalized == QLatin1String("tr") || normalized == QLatin1String("ru")
            || normalized == QLatin1String("de") || normalized == QLatin1String("system"))
            return normalized;
        return QStringLiteral("system");
    }

    static QString resolveCode(const QString &preference, const QLocale &systemLocale = QLocale::system())
    {
        const QString normalized = normalizePreference(preference);
        if (normalized != QLatin1String("system"))
            return normalized;
        switch (systemLocale.language()) {
        case QLocale::Azerbaijani: return QStringLiteral("az");
        case QLocale::Turkish: return QStringLiteral("tr");
        case QLocale::Russian: return QStringLiteral("ru");
        case QLocale::German: return QStringLiteral("de");
        default: return QStringLiteral("en");
        }
    }

    explicit AppLocale(const QString &preference = QStringLiteral("system"),
                       const QLocale &systemLocale = QLocale::system())
        : m_code(resolveCode(preference, systemLocale))
    {
        if (m_code == QLatin1String("en"))
            return;
        QFile catalog(QStringLiteral(":/i18n/%1.json").arg(m_code));
        if (!catalog.open(QIODevice::ReadOnly))
            return;
        const auto doc = QJsonDocument::fromJson(catalog.readAll());
        if (!doc.isObject())
            return;
        const auto object = doc.object();
        values.reserve(object.size());
        for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
            if (it.value().isString())
                values.insert(it.key().toUtf8(), it.value().toString());
        }
    }

    bool isEmpty() const override { return values.isEmpty(); }
    QString resolvedLanguage() const { return m_code; }

    QString translate(const char *, const char *source, const char *, int) const override
    {
        if (!source || values.isEmpty())
            return {};
        return values.value(QByteArray::fromRawData(source, qstrlen(source)));
    }

private:
    QString m_code;
    QHash<QByteArray, QString> values;
};
