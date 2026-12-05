#include "Recovery.hpp"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

#include <algorithm>

namespace nuf::app {

namespace {

QString directory()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/recuperacion");
    QDir().mkpath(dir);
    return dir;
}

QString nufPath(const QString& id) { return directory() + QStringLiteral("/rec-") + id + QStringLiteral(".nuf"); }
QString infoPath(const QString& id) { return directory() + QStringLiteral("/rec-") + id + QStringLiteral(".origen"); }
QString lockPath(const QString& id) { return directory() + QStringLiteral("/rec-") + id + QStringLiteral(".lock"); }

std::filesystem::path toPath(const QString& text)
{
    return std::filesystem::path(text.toStdU16String());
}

// Clave estable de un documento: su ruta absoluta, sin distinguir mayúsculas (Windows) ni tipo de separador.
QString documentKey(const std::filesystem::path& path)
{
    const QFileInfo info(QString::fromStdU16String(path.u16string()));
    QString full = info.canonicalFilePath();
    if (full.isEmpty()) {
        full = info.absoluteFilePath();
    }
    return QDir::cleanPath(full).toLower();
}

} // namespace

Recovery::Recovery()
    : id_(QUuid::createUuid().toString(QUuid::Id128).left(12))
    , lock_(std::make_unique<QLockFile>(lockPath(id_)))
{
    // Solo es «vieja» si su proceso ya no existe, no por la edad (por defecto, 30 s): si no, otra ventana o instancia que busca
    // copias huérfanas tomaría el bloqueo de una ventana viva y ofrecería (y al restaurar, borraría) su copia.
    lock_->setStaleLockTime(0);
    lock_->tryLock(0);
}

Recovery::~Recovery()
{
    finishWriting();
}

void Recovery::finishWriting()
{
    if (writer_.joinable()) {
        writer_.join();
    }
}

bool Recovery::writeAsync(const document::Document& document, const io::ViewState& view, const QString& original)
{
    if (writing_.load()) {
        return false;  // la anterior no ha terminado: no se amontonan
    }
    finishWriting();  // ya terminó: se recoge el hilo
    io::SavePlan plan;
    try {
        plan = io::prepareSave(document, view);
    } catch (const std::exception&) {
        return false;
    }
    const QString info = original + QLatin1Char('\n') + QString::fromStdString(document.name());
    const std::filesystem::path file = toPath(nufPath(id_));
    const QString infoFile = infoPath(id_);
    writing_ = true;
    writer_ = std::thread([this, plan = std::move(plan), info, file, infoFile] {
        try {
            io::writeSave(file, plan);
            QSaveFile out(infoFile);
            if (out.open(QIODevice::WriteOnly)) {
                out.write(info.toUtf8());
                out.commit();
            }
        } catch (...) {
            // No es grave: se reintenta en la siguiente vuelta.
        }
        writing_ = false;
    });
    return true;
}

void Recovery::discard()
{
    finishWriting();
    QFile::remove(nufPath(id_));
    QFile::remove(infoPath(id_));
}

std::vector<Recovery::Orphan> Recovery::orphans()
{
    std::vector<Orphan> found;
    const QDir dir(directory());
    // Bloqueos de sesiones muertas que no dejaron copia: se limpian.
    for (const QFileInfo& entry : dir.entryInfoList({QStringLiteral("rec-*.lock")}, QDir::Files)) {
        const QString id = entry.completeBaseName().mid(4);
        if (!QFile::exists(nufPath(id))) {
            QLockFile stale(entry.absoluteFilePath());
            stale.setStaleLockTime(0);
            if (stale.tryLock(0)) {
                stale.unlock();
            }
        }
    }
    for (const QFileInfo& entry : dir.entryInfoList({QStringLiteral("rec-*.nuf")}, QDir::Files)) {
        const QString id = entry.completeBaseName().mid(4);
        QLockFile probe(lockPath(id));
        probe.setStaleLockTime(0);
        if (!probe.tryLock(0)) {
            continue;  // una ventana viva la está usando
        }
        probe.unlock();
        Orphan orphan;
        orphan.id = id;
        orphan.file = toPath(entry.absoluteFilePath());
        orphan.when = entry.lastModified();
        QFile info(infoPath(id));
        if (info.open(QIODevice::ReadOnly)) {
            const QList<QByteArray> lines = info.readAll().split('\n');
            orphan.original = lines.value(0).isEmpty() ? QString() : QString::fromUtf8(lines.value(0));
            orphan.name = QString::fromUtf8(lines.value(1));
        }
        found.push_back(std::move(orphan));
    }
    std::ranges::sort(found, [](const Orphan& a, const Orphan& b) { return a.when > b.when; });
    return found;
}

void Recovery::remove(const Orphan& orphan)
{
    QFile::remove(nufPath(orphan.id));
    QFile::remove(infoPath(orphan.id));
    QFile::remove(lockPath(orphan.id));
}

QString DocumentLock::lockFileFor(const std::filesystem::path& path)
{
    const QByteArray hash = QCryptographicHash::hash(documentKey(path).toUtf8(), QCryptographicHash::Sha1).toHex();
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/bloqueos");
    return dir + QStringLiteral("/doc-") + QString::fromLatin1(hash.left(24)) + QStringLiteral(".lock");
}

DocumentLock::Result DocumentLock::acquire(const std::filesystem::path& path)
{
    Result result;
    const QString lockPath = lockFileFor(path);
    if (!QDir().mkpath(QFileInfo(lockPath).absolutePath())) {
        return result;  // no se puede escribir: sin bloqueo
    }
    auto file = std::make_unique<QLockFile>(lockPath);
    file->setStaleLockTime(0);  // solo es «vieja» si su proceso ya no existe, no por la edad (editar puede durar horas)
    if (file->tryLock(0)) {
        result.lock.reset(new DocumentLock());
        result.lock->key_ = documentKey(path);
        result.lock->file_ = std::move(file);
        return result;
    }
    result.busy = file->error() == QLockFile::LockFailedError;
    return result;
}

bool DocumentLock::isFor(const std::filesystem::path& path) const
{
    return key_ == documentKey(path);
}

} // namespace nuf::app
