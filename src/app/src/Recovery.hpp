#pragma once

#include <nuf/document/Document.hpp>
#include <nuf/io/DocumentFile.hpp>

#include <QDateTime>
#include <QLockFile>
#include <QString>

#include <atomic>
#include <filesystem>
#include <memory>
#include <thread>
#include <vector>

namespace nuf::app {

// Copia de recuperación del diseño abierto. Vive en la carpeta de datos de la
// aplicación (nunca junto al archivo del usuario, que no se toca). Cada
// ventana tiene la suya, con un archivo de bloqueo: si el proceso muere sin
// borrarla, la siguiente ejecución la encuentra «huérfana» y la ofrece.
class Recovery {
public:
    struct Orphan {
        QString id;
        std::filesystem::path file;  // la copia (.nuf)
        QString original;            // ruta del diseño de origen; vacía si nunca se guardó
        QString name;
        QDateTime when;
    };

    Recovery();
    ~Recovery();
    Recovery(const Recovery&) = delete;
    Recovery& operator=(const Recovery&) = delete;

    // Guarda la copia (reemplaza la anterior). Lo rápido (armar el JSON) se hace aquí y lo lento (escribir en
    // SQLite y en disco, que con OneDrive o un antivirus puede tardar) en un hilo aparte, así que la
    // interfaz no espera. Si la copia anterior aún se está escribiendo, se salta esta vuelta (se reintenta
    // en la siguiente). Devuelve false si se saltó.
    bool writeAsync(const document::Document& document, const io::ViewState& view, const QString& original);
    // Borra la copia (el diseño se guardó o se cerró bien). Si se está escribiendo una, espera a que termine
    // para que no reaparezca después.
    void discard();

    // Copias de sesiones que ya no existen, la más reciente primero.
    static std::vector<Orphan> orphans();
    static void remove(const Orphan& orphan);
    // Espera a que termine la escritura en curso (para pruebas, que necesitan la copia ya en disco).
    void finishWritingForTest() { finishWriting(); }

private:
    void finishWriting();

    QString id_;
    std::unique_ptr<QLockFile> lock_;
    std::thread writer_;
    std::atomic<bool> writing_{false};
};

// Bloqueo de un documento abierto (AU5): avisa a otra ventana o instancia de NufioCAD de que este archivo ya está en
// uso. Vive en la carpeta de datos de la aplicación (nunca junto al archivo del usuario), un archivo por documento
// con el PID de quien lo tiene. Si ese proceso muere sin soltarlo, el siguiente que lo pida lo recupera solo.
class DocumentLock {
public:
    struct Result {
        std::unique_ptr<DocumentLock> lock;  // el bloqueo tomado; nulo si no se pudo
        bool busy = false;                   // true: otra ventana tiene el documento (nulo y «busy» = avisar)
    };

    // Intenta tomar el bloqueo de `path`. Si no se puede escribir la carpeta de datos o falla por otra razón, devuelve
    // nulo y «busy» falso: el documento se abre normal, sin bloqueo.
    static Result acquire(const std::filesystem::path& path);
    // Ruta del archivo de bloqueo que le toca a un documento (para pruebas).
    static QString lockFileFor(const std::filesystem::path& path);

    bool isFor(const std::filesystem::path& path) const;

private:
    DocumentLock() = default;

    QString key_;
    std::unique_ptr<QLockFile> file_;
};

} // namespace nuf::app
