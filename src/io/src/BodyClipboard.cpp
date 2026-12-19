#include "DocumentFileSupport.hpp"

namespace nuf::io {

using namespace detail;

// ---------------------------------------------------------------------------
// Portapapeles de cuerpos (A7)
// ---------------------------------------------------------------------------

namespace {

// Formato: cabecera, suma FNV-1a de 64 bits del resto (8 bytes) y el contenido. La suma se comprueba ANTES de leer nada: el lector
// de BREP de OpenCASCADE no está protegido contra datos manipulados (puede caerse), así que unos bytes dañados no deben llegarle.
constexpr std::string_view kClipboardMagic = "NUFCUERPOS2\n";
constexpr std::uint32_t kClipboardMaxBodies = 10000;

std::uint64_t fnv1a(std::string_view data)
{
    std::uint64_t hash = 14695981039346656037ull;
    for (const char c : data) {
        hash ^= static_cast<unsigned char>(c);
        hash *= 1099511628211ull;
    }
    return hash;
}

void putU32(std::string& out, std::uint32_t value)
{
    for (int i = 0; i < 4; ++i) {
        out.push_back(static_cast<char>((value >> (8 * i)) & 0xFFu));
    }
}

void putString(std::string& out, const std::string& text)
{
    putU32(out, static_cast<std::uint32_t>(text.size()));
    out += text;
}

// Lector que nunca se sale de los datos: cualquier longitud que no cabe es «datos cortados».
class ClipboardReader {
public:
    explicit ClipboardReader(const std::string& bytes)
        : bytes_(bytes)
    {
        if (bytes_.size() < kClipboardMagic.size() || bytes_.compare(0, kClipboardMagic.size(), kClipboardMagic) != 0) {
            throw NufError("El portapapeles no trae cuerpos de NufioCAD");
        }
        pos_ = kClipboardMagic.size();
        if (bytes_.size() - pos_ < 8) {
            throw truncated();
        }
        std::uint64_t stored = 0;
        for (int i = 0; i < 8; ++i) {
            stored |= static_cast<std::uint64_t>(static_cast<unsigned char>(bytes_[pos_ + i])) << (8 * i);
        }
        pos_ += 8;
        if (fnv1a(std::string_view(bytes_).substr(pos_)) != stored) {
            throw truncated();
        }
    }
    std::uint32_t u32()
    {
        if (bytes_.size() - pos_ < 4) {
            throw truncated();
        }
        std::uint32_t value = 0;
        for (int i = 0; i < 4; ++i) {
            value |= static_cast<std::uint32_t>(static_cast<unsigned char>(bytes_[pos_ + i])) << (8 * i);
        }
        pos_ += 4;
        return value;
    }
    std::string str()
    {
        const std::uint32_t size = u32();
        if (size > bytes_.size() - pos_) {
            throw truncated();
        }
        std::string text = bytes_.substr(pos_, size);
        pos_ += size;
        return text;
    }

private:
    static NufError truncated() { return NufError("Los cuerpos copiados están incompletos o dañados"); }
    const std::string& bytes_;
    std::size_t pos_ = 0;
};

} // namespace

BodyClipboardEntry makeClipboardEntry(const geometry::Shape& shape, const std::string& name, const std::string& color)
{
    // Un STEP temporal con nombre único (un número al azar por proceso, hora y contador) para que dos copias a la vez, en este
    // proceso o en otra ventana de NufioCAD, no se pisen.
    static std::atomic<unsigned> counter{0};
    static const unsigned processTag = std::random_device{}();
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const std::filesystem::path path = std::filesystem::temp_directory_path() /
                                       ("nufiocad_copia_" + std::to_string(processTag) + "_" + std::to_string(stamp) + "_" +
                                        std::to_string(counter.fetch_add(1)) + ".step");
    struct Remover {
        std::filesystem::path file;
        ~Remover()
        {
            std::error_code ignored;
            std::filesystem::remove(file, ignored);
        }
    } remover{path};
    geometry::writeStep(path, {shape});
    BodyClipboardEntry entry;
    entry.name = name;
    entry.color = color;
    geometry::StepImport imported = geometry::readStep(path);
    entry.brep = std::move(imported.brep);
    entry.solids = imported.solids;
    return entry;
}

std::string encodeBodyClipboard(const std::string& origin, const std::vector<BodyClipboardEntry>& bodies)
{
    std::string payload;
    putString(payload, origin);
    putU32(payload, static_cast<std::uint32_t>(bodies.size()));
    for (const BodyClipboardEntry& body : bodies) {
        putString(payload, body.name);
        putString(payload, body.color);
        putString(payload, body.brep);
    }
    std::string out(kClipboardMagic);
    const std::uint64_t sum = fnv1a(payload);
    for (int i = 0; i < 8; ++i) {
        out.push_back(static_cast<char>((sum >> (8 * i)) & 0xFFu));
    }
    out += payload;
    return out;
}

std::string bodyClipboardOrigin(const std::string& bytes)
{
    ClipboardReader reader(bytes);
    return reader.str();
}

BodyClipboard decodeBodyClipboard(const std::string& bytes)
{
    ClipboardReader reader(bytes);
    BodyClipboard result;
    result.origin = reader.str();
    const std::uint32_t count = reader.u32();
    if (count == 0) {
        throw NufError("Los cuerpos copiados están vacíos");
    }
    if (count > kClipboardMaxBodies) {
        throw NufError("Los cuerpos copiados están incompletos o dañados");
    }
    for (std::uint32_t i = 0; i < count; ++i) {
        BodyClipboardEntry entry;
        entry.name = reader.str();
        entry.color = reader.str();
        entry.brep = reader.str();
        try {
            entry.solids = static_cast<int>(geometry::shapesFromBrep(entry.brep, "p").size());
        } catch (const std::exception&) {
            throw NufError("Los cuerpos copiados están dañados: no se pueden leer");
        }
        result.bodies.push_back(std::move(entry));
    }
    return result;
}

} // namespace nuf::io
