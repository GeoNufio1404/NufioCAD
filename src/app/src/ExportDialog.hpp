#pragma once

#include "BackgroundRun.hpp"

#include <nuf/document/Feature.hpp>
#include <nuf/geometry/Exchange.hpp>
#include <nuf/geometry/Printability.hpp>

#include <QDialog>

#include <cstdint>
#include <map>
#include <optional>
#include <utility>
#include <vector>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QTimer;
class QLabel;
class QLineEdit;
class QPushButton;
class QListWidget;

namespace nuf::app {

// Archivo > Exportar: formato, cuerpos y calidad de la malla.
class ExportDialog final : public QDialog {
    Q_OBJECT

public:
    enum class Format { Stl, Obj, Step, ThreeMf };
    // Exportar a un archivo (sin nada de impresión 3D: hay quien solo modela), o Imprimir: siempre STL, con la revisión para
    // imprimir y «Mi impresora», y al aceptar se abre en el slicer.
    enum class Mode { Export, Print };

    // `bodies` son los cuerpos del modelo; `checkedKeys` los que se marcan al abrir.
    ExportDialog(const std::vector<document::Body>& bodies, const std::vector<std::string>& checkedKeys,
                 QWidget* parent, Mode mode = Mode::Export);

    Format format() const;
    geometry::MeshQuality quality() const;
    bool onePerBody() const;
    // Un archivo por componente (con todos sus cuerpos); los cuerpos que no están en ninguno salen uno por archivo.
    bool onePerComponent() const;
    // El programa de laminado elegido (solo en el modo Imprimir).
    QString slicerPath() const;
    // Las medidas de la impresora (boquilla y cama) que se usan en la revisión.
    geometry::PrintSettings printSettings() const;
    // Posiciones (en `bodies`) de los cuerpos marcados.
    std::vector<std::size_t> selected() const;
    // El color de filamento elegido para cada cuerpo (0xRRGGBB, uno por cada elemento de `bodies`), solo en 3MF. Sin valor es «no
    // se eligió»: el 3MF le pone el de la paleta de fábrica según su orden, como siempre.
    std::vector<std::optional<std::uint32_t>> filamentColors() const;

    // Extensión sin punto: «stl», «obj» o «step».
    static QString extension(Format format);

signals:
    // Se hizo clic en un aviso que sabe dónde está: el cuerpo (su nombre) y las caras del problema.
    void facesRequested(const QString& body, const std::vector<int>& faces);

private:
    void updateSummary();
    // Cuenta los triángulos de los cuerpos marcados (en segundo plano; lo ya contado no se repite).
    void refreshTriangleCount();
    void showTriangleCount();
    // Revisión de los cuerpos marcados (solo con mallas), en segundo plano. Al exportar, solo los defectos de la malla (abierta,
    // con triángulos al revés…), y solo se ve si hay alguno; al imprimir, además, la revisión para imprimir.
    void runReview();
    void showReview(const std::vector<geometry::PrintIssue>& issues, const std::string& failure);

    void savePrinterSettings() const;
    // Una fila (muestra de color + nombre) por cada cuerpo marcado; solo se ve en 3MF al exportar.
    void rebuildFilaments();

    const std::vector<document::Body>& bodies_;
    QWidget* filaments_ = nullptr;
    std::vector<std::optional<std::uint32_t>> chosenColors_;  // por cuerpo; sin valor = sin elegir
    QComboBox* format_ = nullptr;
    QComboBox* quality_ = nullptr;
    QDoubleSpinBox* customLinear_ = nullptr;   // calidad personalizada: desviación lineal (mm)
    QDoubleSpinBox* customAngular_ = nullptr;  // y angular (grados)
    QListWidget* list_ = nullptr;
    QCheckBox* onePerBody_ = nullptr;
    QCheckBox* onePerComponent_ = nullptr;
    QLabel* summary_ = nullptr;
    QLabel* review_ = nullptr;
    QWidget* printer_ = nullptr;
    QDoubleSpinBox* nozzle_ = nullptr;
    QDoubleSpinBox* bedX_ = nullptr;
    QDoubleSpinBox* bedY_ = nullptr;
    QDoubleSpinBox* bedZ_ = nullptr;
    QDoubleSpinBox* overhang_ = nullptr;
    QTimer* reviewTimer_ = nullptr;
    QLineEdit* slicer_ = nullptr;
    Mode mode_ = Mode::Export;
    QPushButton* ok_ = nullptr;

    // Mallar y revisar tarda (más con roscas o engranajes): va en hilos de trabajo para que marcar un cuerpo o
    // cambiar la calidad no pare la ventana.
    BackgroundRun reviewRun_;
    BackgroundRun countRun_;
    bool countAgain_ = false;  // la selección cambió mientras se contaba
    // Triángulos ya contados por (forma, calidad): marcar o desmarcar un cuerpo no vuelve a mallar los demás.
    std::map<std::pair<const void*, int>, std::size_t> triangles_;
};

} // namespace nuf::app
