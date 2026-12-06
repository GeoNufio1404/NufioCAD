// Pasos extra de la prueba de interfaz del paquete PK4 (ver InterfaceCheckExtras.hpp): varias copias de recuperación
// (F4) y bloqueo de un documento ya abierto (AU5).

#include "InterfaceCheck.hpp"
#include "InterfaceCheckExtras.hpp"
#include "MainWindow.hpp"
#include "Recovery.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFrame>
#include <QPushButton>
#include <QApplication>
#include <QTemporaryDir>
#include <QTimer>

namespace nuf::app {

namespace {

const QString kOriginA = QStringLiteral("C:/prueba/pk4-a.nuf");
const QString kOriginB = QStringLiteral("C:/prueba/pk4-b.nuf");

std::vector<Recovery::Orphan> ours()
{
    std::vector<Recovery::Orphan> found;
    for (const Recovery::Orphan& orphan : Recovery::orphans()) {
        if (orphan.original == kOriginA || orphan.original == kOriginB) {
            found.push_back(orphan);
        }
    }
    return found;
}

QPushButton* buttonOf(QWidget* bar, const QString& text)
{
    for (QPushButton* button : bar->findChildren<QPushButton*>()) {
        if (button->text() == text) {
            return button;
        }
    }
    return nullptr;
}

} // namespace

// Dos copias huérfanas: se ofrece la más reciente; «Descartar» borra solo esa y ofrece la otra, sin perder ninguna.
NUF_EXTRA_STEP(RecoveryTwoCopies, "Recuperación: dos copias huérfanas, una tras otra")
{
    check.waitIdle();
    for (const Recovery::Orphan& old : ours()) {
        Recovery::remove(old);  // restos de una prueba que se cortó
    }
    if (check.window_.hasUnsavedWork() || !check.window_.path_.empty()) {
        check.expect(false, QStringLiteral("el diseño no está vacío: no se puede probar el aviso de recuperación"));
        return;
    }
    {
        Recovery first;
        check.expect(first.writeAsync(check.window_.document_, check.window_.currentView(), kOriginA),
                     QStringLiteral("no se escribió la primera copia"));
        first.finishWritingForTest();
    }
    check.settle(1100);  // la fecha de la segunda es posterior
    {
        Recovery second;
        check.expect(second.writeAsync(check.window_.document_, check.window_.currentView(), kOriginB),
                     QStringLiteral("no se escribió la segunda copia"));
        second.finishWritingForTest();
    }
    check.expect(ours().size() == 2, QStringLiteral("no hay dos copias huérfanas"));
    // La más reciente va primero.
    check.expect(!ours().empty() && ours().front().original == kOriginB, QStringLiteral("la copia más reciente no va primero"));

    const std::size_t before = Recovery::orphans().size();
    check.window_.offerRecovery();
    QFrame* bar = check.window_.recoveryBar_;
    check.expect(bar != nullptr, QStringLiteral("no se ofreció la copia"));
    if (bar != nullptr && before >= 2) {
        QPushButton* discard = buttonOf(bar, QStringLiteral("Descartar"));
        check.expect(discard != nullptr, QStringLiteral("falta el botón Descartar"));
        if (discard != nullptr) {
            discard->click();
            check.settle(50);
            check.expect(Recovery::orphans().size() == before - 1, QStringLiteral("Descartar no borró exactamente una copia"));
            check.expect(check.window_.recoveryBar_ != nullptr, QStringLiteral("tras descartar no se ofreció la siguiente"));
        }
    }
    // Se deja todo limpio: el aviso, y las copias de la prueba (solo esas).
    if (check.window_.recoveryBar_ != nullptr) {
        delete check.window_.recoveryBar_;
        check.window_.recoveryBar_ = nullptr;
    }
    for (const Recovery::Orphan& mine : ours()) {
        Recovery::remove(mine);
    }
    check.expect(ours().empty(), QStringLiteral("no se limpiaron las copias de la prueba"));
}

// Un documento que otra ventana ya tiene: el segundo bloqueo avisa («busy»), al soltar el primero queda libre. Un
// bloqueo viejo de un proceso muerto no se puede simular aquí: se cubre en la guía manual (REC.7).
NUF_EXTRA_STEP(DocumentAlreadyOpen, "Documento ya abierto en otra ventana: bloqueo")
{
    QTemporaryDir dir;
    check.expect(dir.isValid(), QStringLiteral("no hay carpeta temporal"));
    const std::filesystem::path doc = std::filesystem::path((dir.path() + QStringLiteral("/otra.nuf")).toStdU16String());
    DocumentLock::Result first = DocumentLock::acquire(doc);
    check.expect(first.lock != nullptr && !first.busy, QStringLiteral("no se tomó el bloqueo de un documento libre"));
    DocumentLock::Result second = DocumentLock::acquire(doc);
    check.expect(second.lock == nullptr && second.busy, QStringLiteral("un documento ya abierto no se detectó"));
    check.expect(first.lock && first.lock->isFor(doc), QStringLiteral("el bloqueo no es del documento"));
    // La misma ruta con otra forma es el mismo documento: en Windows, otras mayúsculas y separadores; en Linux (donde las
    // mayúsculas sí distinguen archivos), un «/./» de más.
#ifdef Q_OS_WIN
    const std::filesystem::path alias =
        std::filesystem::path((dir.path().toUpper() + QStringLiteral("\\.\\OTRA.NUF")).toStdU16String());
#else
    const std::filesystem::path alias = std::filesystem::path((dir.path() + QStringLiteral("/./otra.nuf")).toStdU16String());
#endif
    check.expect(DocumentLock::lockFileFor(alias) == DocumentLock::lockFileFor(doc),
                 QStringLiteral("la ruta con otra forma da otro bloqueo"));
    first.lock.reset();
    DocumentLock::Result third = DocumentLock::acquire(doc);
    check.expect(third.lock != nullptr && !third.busy, QStringLiteral("al soltarlo no quedó libre"));
    third.lock.reset();
    check.expect(!QFile::exists(DocumentLock::lockFileFor(doc)), QStringLiteral("quedó el archivo de bloqueo"));
}

// Guardar sobre un archivo que otra ventana tiene abierto: no se escribe, se avisa y el bloqueo propio no se pierde.
NUF_EXTRA_STEP(SaveOverLockedFile, "Guardar sobre un archivo abierto en otra ventana: no escribe")
{
    QTemporaryDir dir;
    check.expect(dir.isValid(), QStringLiteral("no hay carpeta temporal"));
    const QString text = dir.path() + QStringLiteral("/ocupado.nuf");
    const std::filesystem::path target = std::filesystem::path(text.toStdU16String());
    DocumentLock::Result other = DocumentLock::acquire(target);  // «la otra ventana»
    check.expect(other.lock != nullptr, QStringLiteral("no se tomó el bloqueo de la otra ventana"));
    const std::filesystem::path pathBefore = check.window_.path_;
    // El aviso es modal: un temporizador lo cierra para que la prueba siga.
    bool warned = false;
    QTimer closer;
    QObject::connect(&closer, &QTimer::timeout, [&] {
        if (QWidget* box = QApplication::activeModalWidget()) {
            warned = true;
            box->close();
        }
    });
    closer.start(30);
    const bool saved = check.window_.writeTo(target);
    closer.stop();
    check.expect(!saved, QStringLiteral("guardó sobre un archivo abierto en otra ventana"));
    check.expect(warned, QStringLiteral("no se avisó"));
    check.expect(!QFile::exists(text), QStringLiteral("se escribió el archivo ocupado"));
    check.expect(check.window_.path_ == pathBefore, QStringLiteral("cambió la ruta del diseño"));
}

} // namespace nuf::app
