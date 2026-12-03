#include "Catalog.h"
#include "Plugins.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTemporaryDir>
#include <QVersionNumber>

#include <archive.h>
#include <archive_entry.h>
#include <openssl/evp.h>
#include <openssl/pem.h>

#include <memory>

namespace {
bool verify(const QByteArray &key, const QByteArray &payload, const QByteArray &signature)
{
    const std::unique_ptr<BIO, decltype(&BIO_free)> pem(BIO_new_mem_buf(key.data(), int(key.size())), BIO_free);
    if (!pem)
        return false;
    const std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> publicKey(
        PEM_read_bio_PUBKEY(pem.get(), nullptr, nullptr, nullptr), EVP_PKEY_free);
    const std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> context(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    return publicKey && context && EVP_PKEY_id(publicKey.get()) == EVP_PKEY_ED25519
        && EVP_DigestVerifyInit(context.get(), nullptr, nullptr, nullptr, publicKey.get()) == 1
        && EVP_DigestVerify(context.get(), reinterpret_cast<const unsigned char *>(signature.data()), signature.size(),
                            reinterpret_cast<const unsigned char *>(payload.data()), payload.size()) == 1;
}

bool unpack(const QByteArray &bytes, const QDir &dir)
{
    const std::unique_ptr<archive, decltype(&archive_read_free)> archive(archive_read_new(), archive_read_free);
    if (!archive || archive_read_support_format_zip(archive.get()) != ARCHIVE_OK
        || archive_read_open_memory(archive.get(), bytes.data(), bytes.size()) != ARCHIVE_OK)
        return false;
    archive_entry *entry = nullptr;
    int count = 0;
    qint64 remaining = 96 * 1024 * 1024;
    int result;
    while ((result = archive_read_next_header(archive.get(), &entry)) == ARCHIVE_OK) {
        const QString name = QString::fromUtf8(archive_entry_pathname(entry));
        const auto parts = name.split('/', Qt::SkipEmptyParts);
        if (++count > 512 || parts.isEmpty() || parts.contains(".") || parts.contains("..")
            || QDir::isAbsolutePath(name) || name.contains('\\') || name.contains(':')
            || archive_entry_symlink(entry) || archive_entry_hardlink(entry))
            return false;
        const QString path = dir.filePath(parts.join('/'));
        if (archive_entry_filetype(entry) == AE_IFDIR) {
            if (!QDir().mkpath(path))
                return false;
            continue;
        }
        if (archive_entry_filetype(entry) != AE_IFREG || !QDir().mkpath(QFileInfo(path).absolutePath()))
            return false;
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly))
            return false;
        char buffer[16384];
        la_ssize_t length;
        while ((length = archive_read_data(archive.get(), buffer, sizeof(buffer))) > 0) {
            remaining -= length;
            if (remaining < 0 || file.write(buffer, length) != length)
                return false;
        }
        if (length < 0 || !file.flush())
            return false;
    }
    return result == ARCHIVE_EOF;
}

QNetworkRequest requestFor(const QUrl &url)
{
    QNetworkRequest request(url);
    request.setTransferTimeout(15000);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    return request;
}

void limitReply(QNetworkReply *reply, qint64 limit)
{
    reply->setReadBufferSize(limit + 1);
    QObject::connect(reply, &QNetworkReply::readyRead, reply, [reply, limit] {
        if (reply->bytesAvailable() > limit)
            reply->abort();
    });
}
}

Catalog::Catalog(Plugins *plugins, QObject *parent) : QObject(parent), m_plugins(plugins)
{
}

void Catalog::finish(const QString &message)
{
    m_busy = false;
    m_status = message;
    emit changed();
}

void Catalog::refresh(const QString &address, const QString &publicKey)
{
    if (m_busy)
        return;
    m_releases.clear();
    const QUrl url(address.trimmed(), QUrl::StrictMode);
    const bool local = url.host() == "localhost" || url.host() == "127.0.0.1";
    if (!url.isValid() || url.host().isEmpty() || !url.userInfo().isEmpty()
        || (url.scheme() != "https" && !(local && url.scheme() == "http"))) {
        finish(tr("Enter an HTTPS catalog URL."));
        return;
    }

    m_busy = true;
    m_index = url;
    m_status = tr("Checking catalog signature…");
    emit changed();
    auto *reply = m_network.get(requestFor(url));
    limitReply(reply, 2 * 1024 * 1024);
    connect(reply, &QNetworkReply::finished, this, [this, reply, key = publicKey.toUtf8()] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError || reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200) {
            finish(tr("The catalog could not be retrieved."));
            return;
        }
        const auto envelope = QJsonDocument::fromJson(reply->readAll()).object();
        const auto payload = QByteArray::fromBase64(envelope.value("payload").toString().toLatin1());
        const auto signature = QByteArray::fromBase64(envelope.value("signature").toString().toLatin1());
        if (!verify(key, payload, signature)) {
            finish(tr("The catalog signature did not match the supplied public key."));
            return;
        }

#if defined(Q_OS_WIN)
        const QString platform = "windows";
#elif defined(Q_OS_ANDROID)
        const QString platform = "android";
#elif defined(Q_OS_MACOS)
        const QString platform = "macos";
#elif defined(Q_OS_LINUX)
        const QString platform = "linux";
#else
        const QString platform = "unknown";
#endif
        QString architecture = QSysInfo::buildCpuArchitecture();
        if (architecture == "aarch64")
            architecture = "arm64";
        QMap<QString, QVariantMap> latest;
        const auto rows = QJsonDocument::fromJson(payload).object().value("releases").toArray();
        for (const auto &value : rows) {
            const auto row = value.toObject().toVariantMap();
            const auto target = row.value("platform").toString();
            const auto cpu = row.value("architecture").toString();
            if ((target != "any" && target != platform) || (cpu != "any" && cpu != architecture))
                continue;
            const QString id = row.value("id").toString();
            const auto version = QVersionNumber::fromString(row.value("release").toString());
            if (id.isEmpty() || version.isNull() || row.value("state") != "published")
                continue;
            const auto selected = latest.value(id);
            const auto selectedVersion = QVersionNumber::fromString(selected.value("release").toString());
            // Prefer the most specific compatible target for equal versions.
            // Platform-specific entries take precedence over platform-agnostic ones.
            const int specificity = (target == platform ? 2 : 0) + (cpu == architecture ? 1 : 0);
            const int selectedSpecificity = (selected.value("platform") == platform ? 2 : 0)
                + (selected.value("architecture") == architecture ? 1 : 0);
            if (selected.isEmpty() || version > selectedVersion
                || (version == selectedVersion && specificity > selectedSpecificity))
                latest.insert(id, row);
        }
        for (const auto &row : std::as_const(latest))
            m_releases.append(row);
        finish(tr("%1 compatible catalog entries").arg(m_releases.size()));
    });
}

void Catalog::install(int index)
{
    if (m_busy || index < 0 || index >= m_releases.size())
        return;
    const auto row = m_releases.at(index).toMap();
    if (row.value("state") != "published")
        return;
    const auto address = m_index.resolved(QUrl(row.value("download").toString()));
    if (address.scheme() != m_index.scheme() || address.authority() != m_index.authority()) {
        finish(tr("The package URL does not belong to this catalog."));
        return;
    }
    m_busy = true;
    m_status = tr("Downloading package…");
    emit changed();
    auto *reply = m_network.get(requestFor(address));
    limitReply(reply, 32 * 1024 * 1024);
    connect(reply, &QNetworkReply::finished, this, [this, reply, row] {
        reply->deleteLater();
        const auto bytes = reply->readAll();
        const auto digest = QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex();
        if (reply->error() != QNetworkReply::NoError || reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200
            || digest != row.value("sha256").toByteArray()) {
            finish(tr("Package download or integrity check failed."));
            return;
        }
        const QDir data(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
        if (!data.mkpath("packages")) {
            finish(tr("The plugin folder could not be created."));
            return;
        }
        QTemporaryDir stage(data.filePath("packages/stage-XXXXXX"));
        const QString destination = data.filePath("packages/" + QString::fromLatin1(digest));
        if (!QFileInfo::exists(destination)) {
            if (!stage.isValid() || !unpack(bytes, QDir(stage.path())) || !QDir().rename(stage.path(), destination)) {
                finish(tr("The package could not be extracted safely."));
                return;
            }
            stage.setAutoRemove(false);
        }
        const QUrl manifest = QUrl::fromLocalFile(QDir(destination).filePath("manifest.json"));
        if (!m_plugins->installManifest(manifest, row.value("id").toString())) {
            finish(m_plugins->error());
            return;
        }
        finish(tr("Package installed. Updates to loaded plugins take effect after restart."));
    });
}
