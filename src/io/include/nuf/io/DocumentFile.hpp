#pragma once

// Guardar y abrir un diseño como archivo .nuf. Se guardan los parámetros de
// las operaciones (en JSON), nunca la geometría: al abrir se recalcula el
// historial.

#include <nuf/document/Document.hpp>
#include <nuf/geometry/Shape.hpp>
#include <nuf/io/NufFile.hpp>

#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace nuf::io {

// Lo que el usuario dejó a la vista; no afecta al modelo pero se recuerda.
struct ViewState {
    std::set<std::string> hiddenBodies;                       // por clave de cuerpo
    std::map<document::FeatureId, bool> sketchVisibility;     // elegida a mano
    bool originVisible = false;
    bool groundVisible = true;
    // Unidad con que se mostraban las medidas al guardar («mm», «cm», «m», «in»); vacía en los archivos anteriores.
    // Es de visualización: no cuenta para decidir si hay cambios sin guardar.
    std::string displayUnit;
    // La cámara al guardar (O6): ojo (3), centro (3), arriba (3), escala y 1 si es ortogonal; vacía en los archivos anteriores. Es de
    // visualización: no cuenta para decidir si hay cambios sin guardar.
    std::vector<double> camera;
    // Solo al abrir: un aviso para quien lo abre (el contenido no coincide con su huella). No se guarda ni cuenta como cambio.
    std::string warning;

    friend bool operator==(const ViewState& a, const ViewState& b)
    {
        return a.hiddenBodies == b.hiddenBodies && a.sketchVisibility == b.sketchVisibility &&
               a.originVisible == b.originVisible && a.groundVisible == b.groundVisible;
    }
};

// Todo lo que se escribe en un archivo, ya armado (JSON de cada operación, parámetros y los BREP importados, que se
// comparten sin copiar). Se arma en el hilo que tiene el documento (es rápido) y se escribe en cualquier otro: así
// guardar no obliga a la interfaz a esperar a SQLite, al disco ni a OneDrive. Es independiente del documento: puede
// seguir cambiando mientras se escribe.
struct SavePlan {
    struct Impl;
    std::shared_ptr<const Impl> impl;
};

// Huella exacta de una operación: la misma serialización que se guarda en el archivo (tipo, id, supresión, expresiones,
// origen y todos sus parámetros: referencias, perfiles, opciones, números), sin el nombre. Dos operaciones con la misma
// huella se guardan igual y, sobre el mismo modelo, se calculan igual. Sirve para saber si lo que se acepta es idéntico a lo
// que se previsualizó (Aceptar sin recalcular, MD3). Es de texto opaco: solo se compara.
std::string featureFingerprint(const document::Feature& feature);

SavePlan prepareSave(const document::Document& document, const ViewState& view, const std::string& thumbnailPng = {});
// Escribe un plan con las mismas garantías que saveDocument. Lanza NufError.
void writeSave(const std::filesystem::path& path, const SavePlan& plan);

// Escribe el diseño (prepareSave y writeSave seguidos). Nunca deja un archivo a medias: se escribe en uno
// temporal junto al destino y luego lo reemplaza; si algo falla, el destino
// queda como estaba. `thumbnailPng` (opcional) es la miniatura que verá la
// lista de recientes. Lanza NufError.
void saveDocument(const std::filesystem::path& path, const document::Document& document, const ViewState& view,
                  const std::string& thumbnailPng = {});

// La miniatura guardada en el archivo, sin abrir el diseño ni recalcularlo.
// nullopt si no tiene o el archivo no se puede leer.
std::optional<std::string> readThumbnail(const std::filesystem::path& path) noexcept;

// Abre un diseño en `document` (con un solo recálculo, conservando el objeto).
// Si el archivo está dañado lanza NufError y el documento no cambia. Las
// operaciones que no se pueden calcular quedan marcadas con error, pero el
// archivo se abre igual.
void loadDocument(const std::filesystem::path& path, document::Document& document, ViewState& view);

// El contenido del archivo como JSON legible (para depurar).
std::string dumpDocument(const std::filesystem::path& path);

// --- Portapapeles de cuerpos (A7): copiar cuerpos de un diseño y pegarlos en otro --------------------------------
// Lo que viaja por el portapapeles del sistema es la forma final de cada cuerpo (BREP ya reparado, como el de un STEP
// importado) con su nombre y color: al pegar, el cuerpo entra como importado, sin la historia paramétrica.
struct BodyClipboardEntry {
    std::string name;
    std::string color;  // «#rrggbb» o vacío
    std::string brep;   // sólidos en BREP binario (el mismo formato que guarda una importación)
    int solids = 0;     // cuántos sólidos trae (no viaja en los datos: se cuenta al leerlos o al prepararlos)
};
struct BodyClipboard {
    std::string origin;  // quién copió (documento y ventana): para distinguir un pegado en el mismo diseño
    std::vector<BodyClipboardEntry> bodies;
};

// Prepara un cuerpo para copiarlo (pasa por un STEP temporal para obtener el BREP reparado). Lanza std::exception
// (GeometryError) si el cuerpo no se puede convertir. Es lento en cuerpos grandes: va en un hilo aparte.
BodyClipboardEntry makeClipboardEntry(const geometry::Shape& shape, const std::string& name, const std::string& color);
std::string encodeBodyClipboard(const std::string& origin, const std::vector<BodyClipboardEntry>& bodies);
// Solo el origen (barato). Lanza NufError si los datos no son de NufioCAD o están cortados.
std::string bodyClipboardOrigin(const std::string& bytes);
// Lee y valida todo (incluido que cada BREP se pueda abrir). Lanza NufError con un mensaje claro si hay algo roto o
// ajeno, o si no trae ningún cuerpo; nunca deja datos a medias.
BodyClipboard decodeBodyClipboard(const std::string& bytes);

} // namespace nuf::io
