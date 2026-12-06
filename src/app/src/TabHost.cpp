#include "TabHost.hpp"

#include "MainWindow.hpp"

#include <QAction>
#include <QCloseEvent>
#include <QDir>
#include <QGuiApplication>
#include <QHelpEvent>
#include <QScreen>
#include <QSettings>
#include <QSize>
#include <QTabBar>
#include <QTabWidget>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

namespace nuf::app {

TabHost::TabHost(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("tabHost"));
    setWindowTitle(QStringLiteral("NufioCAD"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    tabs_ = new QTabWidget(this);
    tabs_->setDocumentMode(true);
    tabs_->setTabsClosable(true);  // la ✕ de cada pestaña
    tabs_->setMovable(true);       // se reordenan arrastrándolas
    tabs_->setUsesScrollButtons(true);
    layout->addWidget(tabs_);

    // «+» en la esquina: una pestaña con un diseño vacío.
    newTabButton_ = new QToolButton(tabs_);
    newTabButton_->setObjectName(QStringLiteral("newTabButton"));
    newTabButton_->setText(QStringLiteral("+"));
    newTabButton_->setAutoRaise(true);
    newTabButton_->setCursor(Qt::PointingHandCursor);
    newTabButton_->setToolTip(QStringLiteral("Nueva pestaña (Ctrl+T)"));
    newTabButton_->setAccessibleName(QStringLiteral("Nueva pestaña"));
    tabs_->setCornerWidget(newTabButton_, Qt::TopRightCorner);
    connect(newTabButton_, &QToolButton::clicked, this, [this] { addTab(true); });

    connect(tabs_, &QTabWidget::tabCloseRequested, this, [this](int index) { closeTab(tabAt(index)); });
    connect(tabs_, &QTabWidget::currentChanged, this, [this] { updateWindowTitle(); });
    // La ayuda de cada pestaña es la ruta completa del archivo: se rehace al mostrarla (guardar con otro nombre, o en otra carpeta,
    // no cambia el texto de la pestaña y no avisaría).
    tabs_->tabBar()->installEventFilter(this);

    // Pasar de una pestaña a otra (Ctrl+Tab también la pasa el propio QTabWidget; aquí se fija lo mismo para todas las teclas).
    nextAction_ = new QAction(this);
    nextAction_->setShortcuts({QKeySequence(Qt::CTRL | Qt::Key_Tab), QKeySequence(Qt::CTRL | Qt::Key_PageDown)});
    connect(nextAction_, &QAction::triggered, this, &TabHost::selectNext);
    addAction(nextAction_);
    previousAction_ = new QAction(this);
    previousAction_->setShortcuts({QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Tab), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Backtab),
                                   QKeySequence(Qt::CTRL | Qt::Key_PageUp)});
    connect(previousAction_, &QAction::triggered, this, &TabHost::selectPrevious);
    addAction(previousAction_);

    // Tamaño inicial: el de siempre, pero nunca más grande que la pantalla disponible; después, el que se guardó.
    {
        const QScreen* current = screen() != nullptr ? screen() : QGuiApplication::primaryScreen();
        const QRect available = current != nullptr ? current->availableGeometry() : QRect(0, 0, 1440, 900);
        resize(std::min(1440, int(available.width() * 0.95)), std::min(900, int(available.height() * 0.95)));
    }
    restoreGeometry(QSettings().value(QStringLiteral("ui/geometry")).toByteArray());  // las pestañas no guardan geometría: solo el anfitrión
}

TabHost::~TabHost() = default;

MainWindow* TabHost::addTab(bool select)
{
    auto* tab = new MainWindow(this, Qt::Widget);
    connect(tab, &MainWindow::titleChanged, this, [this, tab] { updateTab(tab); });
    connect(tab, &MainWindow::newWindowRequested, this, [this] { addTab(true); });
    connect(tab, &MainWindow::openInNewWindowRequested, this, &TabHost::openInTab);
    connect(tab, &MainWindow::quitRequested, this, [this] { requestQuit(); });
    connect(tab, &MainWindow::closeRequested, this, [this, tab] { closeTab(tab); });
    tab->setOpenElsewhereFinder([this, tab](const std::filesystem::path& path) { return jumpToOpenFile(path, tab); });
    const int index = tabs_->addTab(tab, QString());
    updateTab(tab);
    if (select) {
        tabs_->setCurrentIndex(index);
    }
    return tab;
}

int TabHost::tabCount() const
{
    return tabs_->count();
}

MainWindow* TabHost::tabAt(int index) const
{
    return qobject_cast<MainWindow*>(tabs_->widget(index));
}

MainWindow* TabHost::currentTab() const
{
    return qobject_cast<MainWindow*>(tabs_->currentWidget());
}

int TabHost::currentIndex() const
{
    return tabs_->currentIndex();
}

void TabHost::selectTab(MainWindow* tab)
{
    if (const int index = tabs_->indexOf(tab); index >= 0) {
        tabs_->setCurrentIndex(index);
    }
}

void TabHost::selectNext()
{
    if (const int count = tabs_->count(); count > 1) {
        tabs_->setCurrentIndex((tabs_->currentIndex() + 1) % count);
    }
}

void TabHost::selectPrevious()
{
    if (const int count = tabs_->count(); count > 1) {
        tabs_->setCurrentIndex((tabs_->currentIndex() + count - 1) % count);
    }
}

QString TabHost::tabLabel(int index) const
{
    return tabs_->tabText(index);
}

QString TabHost::tabToolTip(int index) const
{
    return tabs_->tabToolTip(index);
}

void TabHost::updateTab(MainWindow* tab)
{
    const int index = tabs_->indexOf(tab);
    if (index < 0) {
        return;
    }
    QString name = tab->displayName();
    if (name.isEmpty()) {
        name = QStringLiteral("Sin título");
    }
    const bool modified = tab->isModified();
    QString shown = name;
    shown.replace(QLatin1Char('&'), QStringLiteral("&&"));  // un «&» del nombre no es una tecla de acceso
    tabs_->setTabText(index, modified ? QStringLiteral("● ") + shown : shown);
    const QString path = tab->filePath();
    tabs_->setTabToolTip(index, path.isEmpty() ? name + QStringLiteral(" (todavía sin archivo)") : QDir::toNativeSeparators(path));
    if (tab == currentTab()) {
        updateWindowTitle();
    }
}

void TabHost::updateWindowTitle()
{
    const MainWindow* tab = currentTab();
    if (tab == nullptr) {
        setWindowTitle(QStringLiteral("NufioCAD"));
        setWindowModified(false);
        return;
    }
    const QString name = tab->displayName().isEmpty() ? QStringLiteral("Sin título") : tab->displayName();
    setWindowTitle(name + QStringLiteral("[*] — NufioCAD"));
    setWindowModified(tab->isModified());
}

bool TabHost::jumpToOpenFile(const std::filesystem::path& path, const MainWindow* except)
{
    for (int i = 0; i < tabs_->count(); ++i) {
        MainWindow* tab = tabAt(i);
        if (tab != nullptr && tab != except && tab->hasFile(path)) {
            tabs_->setCurrentIndex(i);
            return true;
        }
    }
    return false;
}

void TabHost::openInTab(const QString& path)
{
    if (jumpToOpenFile(std::filesystem::path(path.toStdU16String()), nullptr)) {
        return;
    }
    MainWindow* tab = addTab(true);
    if (!tab->openFromCommandLine(path)) {
        closeTab(tab);  // no se pudo abrir (o se canceló): la pestaña en blanco no se queda sobrando
    }
}

bool TabHost::closeTab(MainWindow* tab)
{
    const int index = tabs_->indexOf(tab);
    if (index < 0) {
        return false;
    }
    if (tab->needsSaveQuestion()) {
        tabs_->setCurrentIndex(index);  // se ve cuál es antes de que pregunte
    }
    if (!tab->maybeClose()) {
        return false;
    }
    if (tabs_->count() == 1) {
        addTab(true);  // nunca se queda sin pestañas: la última se cambia por una vacía
    }
    tab->disconnect(this);
    tab->setOpenElsewhereFinder({});
    tabs_->removeTab(tabs_->indexOf(tab));
    tab->hide();
    // No se destruye aquí mismo: puede que esta llamada venga de una acción de la propia pestaña (Ctrl+W, su menú).
    tab->deleteLater();
    updateWindowTitle();
    return true;
}

bool TabHost::confirmAll()
{
    for (int i = 0; i < tabs_->count(); ++i) {
        MainWindow* tab = tabAt(i);
        if (tab == nullptr) {
            continue;
        }
        if (tab->needsSaveQuestion()) {
            tabs_->setCurrentIndex(i);
        }
        if (!tab->confirmClose()) {
            return false;
        }
    }
    return true;
}

bool TabHost::requestQuit()
{
    return close();
}

void TabHost::closeEvent(QCloseEvent* event)
{
    if (!confirmAll()) {
        event->ignore();  // alguien canceló: todas siguen abiertas y con lo suyo (nada se descartó)
        return;
    }
    for (int i = 0; i < tabs_->count(); ++i) {
        if (MainWindow* tab = tabAt(i)) {
            tab->markClosed();
            tab->flushLayout();
        }
    }
    QSettings().setValue(QStringLiteral("ui/geometry"), saveGeometry());
    QWidget::closeEvent(event);
}

void TabHost::applyRequestedSize(const QSize& size)
{
    resize(size);
    if (MainWindow* tab = currentTab()) {
        tab->resize(size.width(), std::max(1, size.height() - tabs_->tabBar()->sizeHint().height()));
        tab->adaptToSize();
    }
}

bool TabHost::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == tabs_->tabBar() && event->type() == QEvent::ToolTip) {
        const auto* help = static_cast<QHelpEvent*>(event);
        if (const int index = tabs_->tabBar()->tabAt(help->pos()); index >= 0) {
            updateTab(tabAt(index));
        }
    }
    return QWidget::eventFilter(watched, event);
}

} // namespace nuf::app
