#pragma once
#include <QFile>
#include <QHash>
#include <QLocale>
#include <QTranslator>

// The host has no translation loader yet. Limit the catalog to Local Link
// objects and the built-in shell that owns its controls.
class LinkLocale final : public QTranslator {
public:
    explicit LinkLocale(QLocale locale = QLocale::system())
    {
        const int column = locale.language()==QLocale::Turkish ? 1 :
                           locale.language()==QLocale::Azerbaijani ? 2 : 0;
        if (!column) return;
        QFile catalog(":/link/LinkTranslations.tsv");
        if (!catalog.open(QIODevice::ReadOnly)) return;
        while (!catalog.atEnd()) {
            const auto fields=catalog.readLine().trimmed().split('\t');
            if (fields.size()==3) values.insert(fields.first(),QString::fromUtf8(fields.at(column)));
        }
    }
    bool isEmpty() const override { return values.isEmpty(); }
    QString translate(const char *context,const char *source,const char *,int) const override
    {
        const QByteArrayView scope(context);
        if (scope!="PlayerShell" && !scope.startsWith("younglion::link::")) return {};
        return values.value(source);
    }
private:
    QHash<QByteArray,QString> values;
};
