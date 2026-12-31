#pragma once
#include "AppLocale.h"

// Compatibility wrapper delegating to the unified application translator.
class LinkLocale final : public QTranslator {
public:
    explicit LinkLocale(QLocale locale = QLocale::system())
        : m_locale(QStringLiteral("system"), locale)
    {
    }
    bool isEmpty() const override { return m_locale.isEmpty(); }
    QString translate(const char *context, const char *source, const char *disambiguation, int n) const override
    {
        return m_locale.translate(context, source, disambiguation, n);
    }

private:
    AppLocale m_locale;
};
