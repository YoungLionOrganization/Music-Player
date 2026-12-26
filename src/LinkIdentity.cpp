#include "LinkIdentity.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QJsonDocument>
#include <QSaveFile>
#include <QUuid>
#include <openssl/ec.h>
#include <openssl/pem.h>
#include <openssl/x509.h>
#include <memory>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <dpapi.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace younglion::link {
QString fingerprint(const QSslCertificate &certificate)
{
    return QString::fromLatin1(certificate.digest(QCryptographicHash::Sha256).toHex());
}

static bool generate(Identity &identity)
{
    const auto name = QUuid::createUuid().toString(QUuid::WithoutBraces).toLatin1();
    std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)> context(
        EVP_PKEY_CTX_new_id(EVP_PKEY_EC, nullptr), EVP_PKEY_CTX_free);
    EVP_PKEY *raw = nullptr;
    if (!context || EVP_PKEY_keygen_init(context.get()) <= 0 ||
        EVP_PKEY_CTX_set_ec_paramgen_curve_nid(context.get(), NID_X9_62_prime256v1) <= 0 ||
        EVP_PKEY_keygen(context.get(), &raw) <= 0) return false;
    std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> key(raw, EVP_PKEY_free);
    std::unique_ptr<X509, decltype(&X509_free)> cert(X509_new(), X509_free);
    if (!cert) return false;
    auto *x = cert.get();
    auto *subject = X509_get_subject_name(x);
    if (!subject || !X509_set_version(x, 2) || !ASN1_INTEGER_set(X509_get_serialNumber(x), 1) ||
        !X509_gmtime_adj(X509_getm_notBefore(x), -300) ||
        !X509_gmtime_adj(X509_getm_notAfter(x), 315360000L) ||
        !X509_NAME_add_entry_by_txt(subject, "CN", MBSTRING_ASC,
            reinterpret_cast<const unsigned char *>(name.constData()), -1, -1, 0) ||
        !X509_set_issuer_name(x, subject) || !X509_set_pubkey(x, raw) ||
        X509_sign(x, raw, EVP_sha256()) <= 0) return false;
    std::unique_ptr<BIO, decltype(&BIO_free)> memory(BIO_new(BIO_s_mem()), BIO_free);
    if (!memory || !PEM_write_bio_PrivateKey(memory.get(), raw, nullptr, nullptr, 0, nullptr, nullptr))
        return false;
    char *bytes = nullptr;
    const auto length = BIO_get_mem_data(memory.get(), &bytes);
    if (length <= 0) return false;
    identity.key = QSslKey(QByteArray(bytes, length), QSsl::Ec);
    if (BIO_reset(memory.get()) != 1 || !PEM_write_bio_X509(memory.get(), x)) return false;
    const auto size = BIO_get_mem_data(memory.get(), &bytes);
    if (size <= 0) return false;
    identity.certificate = QSslCertificate(QByteArray(bytes, size));
    identity.id = QString::fromLatin1(name);
    return !identity.certificate.isNull() && !identity.key.isNull();
}

#ifdef Q_OS_WIN
static QByteArray protect(QByteArray bytes, bool write)
{
    DATA_BLOB input{DWORD(bytes.size()), reinterpret_cast<BYTE *>(bytes.data())}, output{};
    const BOOL ok = write
        ? CryptProtectData(&input, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &output)
        : CryptUnprotectData(&input, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &output);
    if (!ok) return {};
    QByteArray result(reinterpret_cast<char *>(output.pbData), output.cbData);
    SecureZeroMemory(output.pbData, output.cbData);
    LocalFree(output.pbData);
    return result;
}
#else
static bool owned(const QString &path, bool directory)
{
    struct stat st{};
    return lstat(QFile::encodeName(path).constData(), &st) == 0 &&
        (directory ? S_ISDIR(st.st_mode) : (S_ISREG(st.st_mode) && st.st_nlink == 1)) &&
        st.st_uid == geteuid() && !(st.st_mode & 0077);
}
#endif

bool Identity::open(const QString &directory)
{
    *this = Identity{};
    if (!QDir::isAbsolutePath(directory) || QFileInfo(directory).isSymLink()) return false;
    if (!QDir(directory).exists() && !QDir().mkpath(directory)) return false;
#ifndef Q_OS_WIN
    if (!owned(directory, true) &&
        (!QFile::setPermissions(directory, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner)
         || !owned(directory, true))) return false;
#endif
    path = QDir(directory).filePath("identity");
    QFile file(path);
    if (QFileInfo(path).isSymLink()) return false;
    if (!file.exists()) return generate(*this) && save({});
#ifndef Q_OS_WIN
    if (!owned(path, false)) return false;
#endif
    if (!file.open(QIODevice::ReadOnly) || file.size() > 65536) return false;
    auto bytes = file.readAll();
#ifdef Q_OS_WIN
    bytes = protect(bytes, false);
#endif
    const auto record = QJsonDocument::fromJson(bytes).object();
    certificate = QSslCertificate(record.value("cert").toString().toLatin1());
    key = QSslKey(record.value("key").toString().toLatin1(), QSsl::Ec);
    id = certificate.subjectInfo(QSslCertificate::CommonName).value(0);
    pins = record.value("pins").toObject();
    return !QUuid(id).isNull() && !key.isNull() && !certificate.isNull() &&
        certificate.expiryDate() > QDateTime::currentDateTimeUtc() && record.value("pins").isObject();
}

bool Identity::save(const QJsonObject &next)
{
    if (path.isEmpty() || key.isNull() || next.size() > 128) return false;
    auto data = QJsonDocument(QJsonObject{{"cert",QString::fromLatin1(certificate.toPem())},
        {"key",QString::fromLatin1(key.toPem())},{"pins",next}}).toJson(QJsonDocument::Compact);
#ifdef Q_OS_WIN
    data = protect(data, true);
#endif
    QSaveFile file(path);
    if (data.isEmpty() || !file.open(QIODevice::WriteOnly)) return false;
#ifndef Q_OS_WIN
    if (!file.setPermissions(QFile::ReadOwner | QFile::WriteOwner)) return false;
#endif
    if (file.write(data) != data.size() || !file.commit()) return false;
    pins = next;
    return true;
}

bool Identity::trusted(const QString &peer, const QString &value) const
{
    return value.size() == 64 && pins.value(peer).toString() == value;
}

bool Identity::remember(const QString &peer, const QString &value)
{
    if (peer == id || QUuid(peer).isNull() || peer.size() != 36 || value.size() != 64 ||
        QByteArray::fromHex(value.toLatin1()).toHex() != value.toLatin1()) return false;
    if (pins.contains(peer)) return trusted(peer, value);
    auto next = pins;
    next.insert(peer, value);
    return save(next);
}

bool Identity::forget(const QString &peer)
{
    auto next = pins;
    next.remove(peer);
    return save(next);
}
}
