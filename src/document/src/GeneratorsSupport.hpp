#pragma once

// Piezas internas compartidas por los archivos de generadores (Generators*.cpp). No es API pública.

#include <nuf/document/Generators.hpp>

#include <array>
#include <functional>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace nuf::document::detail {

std::string number(double value);
std::vector<GeneratorField> grouped(std::vector<GeneratorField> fields, std::initializer_list<std::pair<const char*, const char*>> starts);
double answer(const GeneratorValues& v, const char* key, double missing = 0.0);
Generator::ArrowSpec worldArrow(char axis, std::function<std::array<double, 3>(const GeneratorValues&)> at, std::function<double(const GeneratorValues&)> length = {}, bool centered = false);

// Los generadores (cada uno en su archivo; Generators.cpp arma la lista).
std::function<double(const GeneratorValues&)> backwards(const char* key);

// Los generadores (cada uno en su archivo; Generators.cpp arma la lista).
const Generator& lightboxGenerator();
const Generator& boxWithLidGenerator();
const Generator& jarWithLidGenerator();
const Generator& signGenerator();
const Generator& gearPairGenerator();
const Generator& internalGearGenerator();
const Generator& rackAndPinionGenerator();
const Generator& wormAndWheelGenerator();
const Generator& bevelPairGenerator();
const Generator& planetaryGearGenerator();

} // namespace nuf::document::detail
