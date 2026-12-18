// Lectura del XML del SVG (etiquetas y atributos) sin copiar cadenas.
#include "SvgSupport.hpp"

namespace nuf::sketch::svg {

// El contenido de una etiqueta (entre «<» y «>»), que empieza en text[from] y acaba antes de text[to]. Los atributos se
// añaden a «attrs».
void parseTag(std::string_view text, std::size_t from, std::size_t to, std::vector<Attr>& attrs, TagHead& tag)
{
    std::size_t i = from;
    if (i < to && text[i] == '/') {
        tag.closing = true;
        ++i;
    }
    if (to > from && text[to - 1] == '/') {
        tag.selfClosing = true;
        --to;
    }
    const std::size_t nameStart = i;
    while (i < to && !std::isspace(static_cast<unsigned char>(text[i]))) {
        ++i;
    }
    tag.nameOff = std::uint32_t(nameStart);
    tag.nameLen = std::uint32_t(i - nameStart);
    // Sin el prefijo de espacio de nombres («svg:path» → «path»).
    if (const auto colon = text.substr(nameStart, i - nameStart).find(':'); colon != std::string_view::npos) {
        tag.nameOff += std::uint32_t(colon + 1);
        tag.nameLen -= std::uint32_t(colon + 1);
    }
    tag.attrBegin = std::uint32_t(attrs.size());
    if (tag.closing) {
        return;  // en un cierre no importan los atributos
    }
    while (i < to) {
        while (i < to && std::isspace(static_cast<unsigned char>(text[i]))) {
            ++i;
        }
        const std::size_t keyStart = i;
        while (i < to && text[i] != '=' && !std::isspace(static_cast<unsigned char>(text[i]))) {
            ++i;
        }
        const std::size_t keyEnd = i;
        while (i < to && (std::isspace(static_cast<unsigned char>(text[i])) || text[i] == '=')) {
            ++i;
        }
        if (i >= to || (text[i] != '"' && text[i] != '\'')) {
            if (keyEnd == keyStart) {
                break;
            }
            continue;
        }
        const char quote = text[i++];
        const std::size_t valueStart = i;
        while (i < to && text[i] != quote) {
            ++i;
        }
        if (keyEnd > keyStart) {  // un «=""» suelto, sin nombre, no es un atributo: no se guarda
            attrs.push_back({std::uint32_t(keyStart), std::uint32_t(keyEnd - keyStart), std::uint32_t(valueStart), std::uint32_t(i - valueStart)});
            // Cada atributo cuenta como mínimo 8 bytes: buscar en miles de atributos cuesta aunque midan poco.
            tag.attrBytes += std::uint32_t(keyEnd - keyStart) + std::uint32_t(i - valueStart) + 8;
            ++tag.attrCount;
        }
        ++i;
    }
}

// Lee las etiquetas en un árbol, sin recursión (la anidación del archivo no gasta pila). «text» tiene que vivir más que el
// documento y medir menos de 4 GiB.
Document parseDocument(std::string_view text)
{
    Document doc;
    doc.text = text;
    doc.nodes.emplace_back();
    struct Open {
        std::string_view name;
        int node;  // −1 si se omite por anidar demasiado
    };
    std::vector<Open> open;
    std::map<std::string_view, int> openCount;  // cuántas hay abiertas de cada nombre: cierres sueltos en O(log n)

    std::size_t pos = 0;
    while (pos < text.size()) {
        const std::size_t lt = text.find('<', pos);
        if (lt == std::string_view::npos) {
            break;
        }
        if (text.compare(lt, 4, "<!--") == 0) {
            const std::size_t end = text.find("-->", lt);
            pos = end == std::string_view::npos ? text.size() : end + 3;
            continue;
        }
        if (text.compare(lt, 9, "<![CDATA[") == 0) {
            const std::size_t end = text.find("]]>", lt);
            pos = end == std::string_view::npos ? text.size() : end + 3;
            continue;
        }
        if (text.compare(lt, 2, "<?") == 0 || text.compare(lt, 2, "<!") == 0) {
            const std::size_t end = text.find('>', lt);
            pos = end == std::string_view::npos ? text.size() : end + 1;
            continue;
        }
        // El final de la etiqueta: el primer «>» fuera de comillas.
        std::size_t gt = lt + 1;
        char quote = 0;
        while (gt < text.size() && (quote != 0 || text[gt] != '>')) {
            if (quote != 0 && text[gt] == quote) {
                quote = 0;
            } else if (quote == 0 && (text[gt] == '"' || text[gt] == '\'')) {
                quote = text[gt];
            }
            ++gt;
        }
        if (gt >= text.size()) {
            doc.incomplete = true;  // el archivo se corta dentro de una etiqueta
            break;
        }
        TagHead tag;
        parseTag(text, lt + 1, gt, doc.attrs, tag);
        pos = gt + 1;
        const std::string_view name = text.substr(tag.nameOff, tag.nameLen);
        if (name.empty()) {
            doc.attrs.resize(tag.attrBegin);
            continue;
        }
        if (tag.closing) {
            const auto count = openCount.find(name);
            if (count == openCount.end() || count->second == 0) {
                doc.incomplete = true;  // cierre sin apertura
                continue;
            }
            // Se cierra hasta la etiqueta del mismo nombre; si había otras abiertas por medio, estaban mal cerradas.
            while (!open.empty()) {
                const bool match = open.back().name == name;
                --openCount[open.back().name];
                open.pop_back();
                if (match) {
                    break;
                }
                doc.incomplete = true;
            }
            continue;
        }
        const int parent = open.empty() ? 0 : open.back().node;
        int index = -1;
        if (parent < 0 || open.size() >= kMaxNesting) {
            ++doc.tooDeep;
            doc.attrs.resize(tag.attrBegin);
        } else {
            index = int(doc.nodes.size());
            Node node;
            node.nameOff = tag.nameOff;
            node.nameLen = tag.nameLen;
            node.attrBegin = tag.attrBegin;
            node.attrCount = tag.attrCount;
            node.attrBytes = tag.attrBytes;
            doc.nodes.push_back(node);
            Node& up = doc.nodes[std::size_t(parent)];
            if (up.lastChild < 0) {
                up.firstChild = index;
            } else {
                doc.nodes[std::size_t(up.lastChild)].nextSibling = index;
            }
            doc.nodes[std::size_t(parent)].lastChild = index;
        }
        if (!tag.selfClosing) {
            ++openCount[name];
            open.push_back({name, index});
        }
    }
    if (!open.empty()) {
        doc.incomplete = true;
    }
    return doc;
}

} // namespace nuf::sketch::svg
