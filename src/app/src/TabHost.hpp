#pragma once

#include <QString>
#include <QWidget>

#include <filesystem>

class QAction;
class QCloseEvent;
class QEvent;
class QSize;
class QTabWidget;
class QToolButton;

namespace nuf::app {

class MainWindow;

// El anfitrión de pestañas: la ventana de nivel superior de NufioCAD. Cada pestaña tiene una MainWindow completa (cinta, paneles, visor,
// documento, historial, copia de recuperación) metida dentro como widget; el anfitrión solo sabe de pestañas: abrir, cerrar, ordenar,
// poner delante, y salir de todo preguntando antes pestaña por pestaña. No toca el contenido de ninguna.
//
// Siempre hay al menos una pestaña: al cerrar la última queda una vacía (el programa se cierra con Salir o con la ✕ de la ventana).
class TabHost final : public QWidget {
    Q_OBJECT

public:
    explicit TabHost(QWidget* parent = nullptr);
    ~TabHost() override;

    // Una pestaña nueva con un diseño vacío, al final. `select`: ponerla delante.
    MainWindow* addTab(bool select = true);
    int tabCount() const;
    MainWindow* tabAt(int index) const;
    MainWindow* currentTab() const;
    int currentIndex() const;
    void selectTab(MainWindow* tab);
    void selectNext();      // Ctrl+Tab, Ctrl+AvPág: da la vuelta al llegar al final
    void selectPrevious();  // Ctrl+Mayús+Tab, Ctrl+RePág

    // El texto de la pestaña (el nombre, con «●» delante si hay cambios sin guardar) y su ayuda (la ruta completa).
    QString tabLabel(int index) const;
    QString tabToolTip(int index) const;
    QToolButton* newTabButton() const { return newTabButton_; }

    // Cierra la pestaña tras preguntar si guardar (la pone delante si va a preguntar). false si el usuario canceló. Al cerrar la última
    // queda una pestaña vacía.
    bool closeTab(MainWindow* tab);
    // Abre el archivo: si otra pestaña ya lo tiene, salta a ella; si no, en una pestaña nueva (se quita si no se pudo abrir).
    void openInTab(const QString& path);
    // Salir de todo: pregunta pestaña por pestaña (poniendo delante cada una con cambios). Si el usuario cancela en cualquiera, nada se
    // cierra ni se descarta y devuelve false; si no, cierra la ventana (y con ella el programa) y devuelve true.
    bool requestQuit();

    // Para --tamano: el tamaño de la ventana del anfitrión y, descontada la barra de pestañas, el de la primera pestaña.
    void applyRequestedSize(const QSize& size);

protected:
    void closeEvent(QCloseEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void updateTab(MainWindow* tab);
    void updateWindowTitle();
    bool jumpToOpenFile(const std::filesystem::path& path, const MainWindow* except);
    bool confirmAll();  // pregunta por todas; no descarta nada

    QTabWidget* tabs_ = nullptr;
    QToolButton* newTabButton_ = nullptr;
    QAction* nextAction_ = nullptr;
    QAction* previousAction_ = nullptr;
};

} // namespace nuf::app
