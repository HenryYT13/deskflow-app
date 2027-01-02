#pragma once

#include <cstdint>
#include <cstdio>

namespace deskflow::chemistry {

constexpr int kElementCount = 118;
constexpr int kGridCols = 18;
constexpr int kGridRows = 9; // Rows 0..6 main table, row 7 Lanthanides (57-71), row 8 Actinides (89-103)

enum ElementCategory : uint8_t {
  CAT_NONMETAL = 0,
  CAT_NOBLE_GAS = 1,
  CAT_ALKALI = 2,
  CAT_ALKALINE_EARTH = 3,
  CAT_METALLOID = 4,
  CAT_HALOGEN = 5,
  CAT_POST_TRANSITION = 6,
  CAT_TRANSITION = 7,
  CAT_LANTHANIDE = 8,
  CAT_ACTINIDE = 9
};

enum ElementPhase : uint8_t {
  PHASE_SOLID = 0,
  PHASE_LIQUID = 1,
  PHASE_GAS = 2
};

struct PeriodicElement {
  uint8_t z;
  char sym[3];
  uint8_t period;
  uint8_t group; // 1..18, or 0 for f-block (Lanthanides / Actinides)
  uint8_t row;   // 0..8
  uint8_t col;   // 0..17
  uint8_t cat;
  uint8_t phase;
  uint8_t synthetic;
  uint16_t massX100; // Standard atomic weight * 100 (or integer mass * 100 if synthetic)
  const char* name;
};

inline uint16_t categoryColor565(uint8_t cat) {
  switch (cat) {
    case CAT_NONMETAL:        return 0x15F0; // Emerald Green
    case CAT_NOBLE_GAS:       return 0xC198; // Magenta / Violet
    case CAT_ALKALI:          return 0xE224; // Crimson / Red-Orange
    case CAT_ALKALINE_EARTH:  return 0xFD20; // Amber
    case CAT_METALLOID:       return 0x1DF1; // Teal
    case CAT_HALOGEN:         return 0xEFE0; // Bright Yellow
    case CAT_POST_TRANSITION: return 0x4B5F; // Cornflower Blue
    case CAT_TRANSITION:      return 0x3DFE; // Sky Cyan
    case CAT_LANTHANIDE:      return 0xA2FA; // Purple
    case CAT_ACTINIDE:        return 0xF2B2; // Rose Pink
    default:                  return 0x94F2;
  }
}

inline const char* categoryName(uint8_t cat, bool english) {
  switch (cat) {
    case CAT_NONMETAL:        return english ? "Nonmetal"        : "Phi kim";
    case CAT_NOBLE_GAS:       return english ? "Noble gas"       : "Khí hiếm";
    case CAT_ALKALI:          return english ? "Alkali metal"    : "Kim loại kiềm";
    case CAT_ALKALINE_EARTH:  return english ? "Alkaline earth"  : "Kiềm thổ";
    case CAT_METALLOID:       return english ? "Metalloid"       : "Á kim";
    case CAT_HALOGEN:         return english ? "Halogen"         : "Halogen";
    case CAT_POST_TRANSITION: return english ? "Post-transition" : "KL hậu chuyển tiếp";
    case CAT_TRANSITION:      return english ? "Transition"      : "KL chuyển tiếp";
    case CAT_LANTHANIDE:      return english ? "Lanthanide"      : "Họ Lantan";
    case CAT_ACTINIDE:        return english ? "Actinide"        : "Họ Actini";
    default:                  return english ? "Element"         : "Nguyên tố";
  }
}

inline const char* phaseName(uint8_t phase, bool english) {
  switch (phase) {
    case PHASE_LIQUID: return english ? "Liquid" : "Lỏng";
    case PHASE_GAS:    return english ? "Gas"    : "Khí";
    default:           return english ? "Solid"  : "Rắn";
  }
}

inline void formatAtomicMass(const PeriodicElement& e, char* out, size_t outCap) {
  if (!out || outCap == 0) return;
  if (e.synthetic) {
    std::snprintf(out, outCap, "[%u]", static_cast<unsigned>(e.massX100 / 100));
  } else {
    std::snprintf(out, outCap, "%u.%02u",
                  static_cast<unsigned>(e.massX100 / 100),
                  static_cast<unsigned>(e.massX100 % 100));
  }
}

// Complete IUPAC 118-element Periodic Table (stored in Flash .rodata, 0 bytes SRAM).
inline constexpr PeriodicElement kPeriodicElements[kElementCount] = {
  // Period 1
  {  1, "H",  1,  1, 0,  0, CAT_NONMETAL,        PHASE_GAS,    0,   101, "Hydrogen" },
  {  2, "He", 1, 18, 0, 17, CAT_NOBLE_GAS,       PHASE_GAS,    0,   400, "Helium" },
  // Period 2
  {  3, "Li", 2,  1, 1,  0, CAT_ALKALI,          PHASE_SOLID,  0,   694, "Lithium" },
  {  4, "Be", 2,  2, 1,  1, CAT_ALKALINE_EARTH,  PHASE_SOLID,  0,   901, "Beryllium" },
  {  5, "B",  2, 13, 1, 12, CAT_METALLOID,       PHASE_SOLID,  0,  1081, "Boron" },
  {  6, "C",  2, 14, 1, 13, CAT_NONMETAL,        PHASE_SOLID,  0,  1201, "Carbon" },
  {  7, "N",  2, 15, 1, 14, CAT_NONMETAL,        PHASE_GAS,    0,  1401, "Nitrogen" },
  {  8, "O",  2, 16, 1, 15, CAT_NONMETAL,        PHASE_GAS,    0,  1600, "Oxygen" },
  {  9, "F",  2, 17, 1, 16, CAT_HALOGEN,         PHASE_GAS,    0,  1900, "Fluorine" },
  { 10, "Ne", 2, 18, 1, 17, CAT_NOBLE_GAS,       PHASE_GAS,    0,  2018, "Neon" },
  // Period 3
  { 11, "Na", 3,  1, 2,  0, CAT_ALKALI,          PHASE_SOLID,  0,  2299, "Sodium" },
  { 12, "Mg", 3,  2, 2,  1, CAT_ALKALINE_EARTH,  PHASE_SOLID,  0,  2431, "Magnesium" },
  { 13, "Al", 3, 13, 2, 12, CAT_POST_TRANSITION, PHASE_SOLID,  0,  2698, "Aluminium" },
  { 14, "Si", 3, 14, 2, 13, CAT_METALLOID,       PHASE_SOLID,  0,  2809, "Silicon" },
  { 15, "P",  3, 15, 2, 14, CAT_NONMETAL,        PHASE_SOLID,  0,  3097, "Phosphorus" },
  { 16, "S",  3, 16, 2, 15, CAT_NONMETAL,        PHASE_SOLID,  0,  3206, "Sulfur" },
  { 17, "Cl", 3, 17, 2, 16, CAT_HALOGEN,         PHASE_GAS,    0,  3545, "Chlorine" },
  { 18, "Ar", 3, 18, 2, 17, CAT_NOBLE_GAS,       PHASE_GAS,    0,  3995, "Argon" },
  // Period 4
  { 19, "K",  4,  1, 3,  0, CAT_ALKALI,          PHASE_SOLID,  0,  3910, "Potassium" },
  { 20, "Ca", 4,  2, 3,  1, CAT_ALKALINE_EARTH,  PHASE_SOLID,  0,  4008, "Calcium" },
  { 21, "Sc", 4,  3, 3,  2, CAT_TRANSITION,      PHASE_SOLID,  0,  4496, "Scandium" },
  { 22, "Ti", 4,  4, 3,  3, CAT_TRANSITION,      PHASE_SOLID,  0,  4787, "Titanium" },
  { 23, "V",  4,  5, 3,  4, CAT_TRANSITION,      PHASE_SOLID,  0,  5094, "Vanadium" },
  { 24, "Cr", 4,  6, 3,  5, CAT_TRANSITION,      PHASE_SOLID,  0,  5200, "Chromium" },
  { 25, "Mn", 4,  7, 3,  6, CAT_TRANSITION,      PHASE_SOLID,  0,  5494, "Manganese" },
  { 26, "Fe", 4,  8, 3,  7, CAT_TRANSITION,      PHASE_SOLID,  0,  5585, "Iron" },
  { 27, "Co", 4,  9, 3,  8, CAT_TRANSITION,      PHASE_SOLID,  0,  5893, "Cobalt" },
  { 28, "Ni", 4, 10, 3,  9, CAT_TRANSITION,      PHASE_SOLID,  0,  5869, "Nickel" },
  { 29, "Cu", 4, 11, 3, 10, CAT_TRANSITION,      PHASE_SOLID,  0,  6355, "Copper" },
  { 30, "Zn", 4, 12, 3, 11, CAT_TRANSITION,      PHASE_SOLID,  0,  6538, "Zinc" },
  { 31, "Ga", 4, 13, 3, 12, CAT_POST_TRANSITION, PHASE_SOLID,  0,  6972, "Gallium" },
  { 32, "Ge", 4, 14, 3, 13, CAT_METALLOID,       PHASE_SOLID,  0,  7263, "Germanium" },
  { 33, "As", 4, 15, 3, 14, CAT_METALLOID,       PHASE_SOLID,  0,  7492, "Arsenic" },
  { 34, "Se", 4, 16, 3, 15, CAT_NONMETAL,        PHASE_SOLID,  0,  7897, "Selenium" },
  { 35, "Br", 4, 17, 3, 16, CAT_HALOGEN,         PHASE_LIQUID, 0,  7990, "Bromine" },
  { 36, "Kr", 4, 18, 3, 17, CAT_NOBLE_GAS,       PHASE_GAS,    0,  8380, "Krypton" },
  // Period 5
  { 37, "Rb", 5,  1, 4,  0, CAT_ALKALI,          PHASE_SOLID,  0,  8547, "Rubidium" },
  { 38, "Sr", 5,  2, 4,  1, CAT_ALKALINE_EARTH,  PHASE_SOLID,  0,  8762, "Strontium" },
  { 39, "Y",  5,  3, 4,  2, CAT_TRANSITION,      PHASE_SOLID,  0,  8891, "Yttrium" },
  { 40, "Zr", 5,  4, 4,  3, CAT_TRANSITION,      PHASE_SOLID,  0,  9122, "Zirconium" },
  { 41, "Nb", 5,  5, 4,  4, CAT_TRANSITION,      PHASE_SOLID,  0,  9291, "Niobium" },
  { 42, "Mo", 5,  6, 4,  5, CAT_TRANSITION,      PHASE_SOLID,  0,  9595, "Molybdenum" },
  { 43, "Tc", 5,  7, 4,  6, CAT_TRANSITION,      PHASE_SOLID,  1,  9800, "Technetium" },
  { 44, "Ru", 5,  8, 4,  7, CAT_TRANSITION,      PHASE_SOLID,  0, 10107, "Ruthenium" },
  { 45, "Rh", 5,  9, 4,  8, CAT_TRANSITION,      PHASE_SOLID,  0, 10291, "Rhodium" },
  { 46, "Pd", 5, 10, 4,  9, CAT_TRANSITION,      PHASE_SOLID,  0, 10642, "Palladium" },
  { 47, "Ag", 5, 11, 4, 10, CAT_TRANSITION,      PHASE_SOLID,  0, 10787, "Silver" },
  { 48, "Cd", 5, 12, 4, 11, CAT_TRANSITION,      PHASE_SOLID,  0, 11241, "Cadmium" },
  { 49, "In", 5, 13, 4, 12, CAT_POST_TRANSITION, PHASE_SOLID,  0, 11482, "Indium" },
  { 50, "Sn", 5, 14, 4, 13, CAT_POST_TRANSITION, PHASE_SOLID,  0, 11871, "Tin" },
  { 51, "Sb", 5, 15, 4, 14, CAT_METALLOID,       PHASE_SOLID,  0, 12176, "Antimony" },
  { 52, "Te", 5, 16, 4, 15, CAT_METALLOID,       PHASE_SOLID,  0, 12760, "Tellurium" },
  { 53, "I",  5, 17, 4, 16, CAT_HALOGEN,         PHASE_SOLID,  0, 12690, "Iodine" },
  { 54, "Xe", 5, 18, 4, 17, CAT_NOBLE_GAS,       PHASE_GAS,    0, 13129, "Xenon" },
  // Period 6 (s-block)
  { 55, "Cs", 6,  1, 5,  0, CAT_ALKALI,          PHASE_SOLID,  0, 13291, "Caesium" },
  { 56, "Ba", 6,  2, 5,  1, CAT_ALKALINE_EARTH,  PHASE_SOLID,  0, 13733, "Barium" },
  // Lanthanides (row 7, cols 2..16)
  { 57, "La", 6,  0, 7,  2, CAT_LANTHANIDE,      PHASE_SOLID,  0, 13891, "Lanthanum" },
  { 58, "Ce", 6,  0, 7,  3, CAT_LANTHANIDE,      PHASE_SOLID,  0, 14012, "Cerium" },
  { 59, "Pr", 6,  0, 7,  4, CAT_LANTHANIDE,      PHASE_SOLID,  0, 14091, "Praseodymium" },
  { 60, "Nd", 6,  0, 7,  5, CAT_LANTHANIDE,      PHASE_SOLID,  0, 14424, "Neodymium" },
  { 61, "Pm", 6,  0, 7,  6, CAT_LANTHANIDE,      PHASE_SOLID,  1, 14500, "Promethium" },
  { 62, "Sm", 6,  0, 7,  7, CAT_LANTHANIDE,      PHASE_SOLID,  0, 15036, "Samarium" },
  { 63, "Eu", 6,  0, 7,  8, CAT_LANTHANIDE,      PHASE_SOLID,  0, 15196, "Europium" },
  { 64, "Gd", 6,  0, 7,  9, CAT_LANTHANIDE,      PHASE_SOLID,  0, 15725, "Gadolinium" },
  { 65, "Tb", 6,  0, 7, 10, CAT_LANTHANIDE,      PHASE_SOLID,  0, 15893, "Terbium" },
  { 66, "Dy", 6,  0, 7, 11, CAT_LANTHANIDE,      PHASE_SOLID,  0, 16250, "Dysprosium" },
  { 67, "Ho", 6,  0, 7, 12, CAT_LANTHANIDE,      PHASE_SOLID,  0, 16493, "Holmium" },
  { 68, "Er", 6,  0, 7, 13, CAT_LANTHANIDE,      PHASE_SOLID,  0, 16726, "Erbium" },
  { 69, "Tm", 6,  0, 7, 14, CAT_LANTHANIDE,      PHASE_SOLID,  0, 16893, "Thulium" },
  { 70, "Yb", 6,  0, 7, 15, CAT_LANTHANIDE,      PHASE_SOLID,  0, 17305, "Ytterbium" },
  { 71, "Lu", 6,  0, 7, 16, CAT_LANTHANIDE,      PHASE_SOLID,  0, 17497, "Lutetium" },
  // Period 6 (d/p-block)
  { 72, "Hf", 6,  4, 5,  3, CAT_TRANSITION,      PHASE_SOLID,  0, 17849, "Hafnium" },
  { 73, "Ta", 6,  5, 5,  4, CAT_TRANSITION,      PHASE_SOLID,  0, 18095, "Tantalum" },
  { 74, "W",  6,  6, 5,  5, CAT_TRANSITION,      PHASE_SOLID,  0, 18384, "Tungsten" },
  { 75, "Re", 6,  7, 5,  6, CAT_TRANSITION,      PHASE_SOLID,  0, 18621, "Rhenium" },
  { 76, "Os", 6,  8, 5,  7, CAT_TRANSITION,      PHASE_SOLID,  0, 19023, "Osmium" },
  { 77, "Ir", 6,  9, 5,  8, CAT_TRANSITION,      PHASE_SOLID,  0, 19222, "Iridium" },
  { 78, "Pt", 6, 10, 5,  9, CAT_TRANSITION,      PHASE_SOLID,  0, 19508, "Platinum" },
  { 79, "Au", 6, 11, 5, 10, CAT_TRANSITION,      PHASE_SOLID,  0, 19697, "Gold" },
  { 80, "Hg", 6, 12, 5, 11, CAT_TRANSITION,      PHASE_LIQUID, 0, 20059, "Mercury" },
  { 81, "Tl", 6, 13, 5, 12, CAT_POST_TRANSITION, PHASE_SOLID,  0, 20438, "Thallium" },
  { 82, "Pb", 6, 14, 5, 13, CAT_POST_TRANSITION, PHASE_SOLID,  0, 20720, "Lead" },
  { 83, "Bi", 6, 15, 5, 14, CAT_POST_TRANSITION, PHASE_SOLID,  0, 20898, "Bismuth" },
  { 84, "Po", 6, 16, 5, 15, CAT_POST_TRANSITION, PHASE_SOLID,  1, 20900, "Polonium" },
  { 85, "At", 6, 17, 5, 16, CAT_HALOGEN,         PHASE_SOLID,  1, 21000, "Astatine" },
  { 86, "Rn", 6, 18, 5, 17, CAT_NOBLE_GAS,       PHASE_GAS,    1, 22200, "Radon" },
  // Period 7 (s-block)
  { 87, "Fr", 7,  1, 6,  0, CAT_ALKALI,          PHASE_SOLID,  1, 22300, "Francium" },
  { 88, "Ra", 7,  2, 6,  1, CAT_ALKALINE_EARTH,  PHASE_SOLID,  1, 22600, "Radium" },
  // Actinides (row 8, cols 2..16)
  { 89, "Ac", 7,  0, 8,  2, CAT_ACTINIDE,        PHASE_SOLID,  1, 22700, "Actinium" },
  { 90, "Th", 7,  0, 8,  3, CAT_ACTINIDE,        PHASE_SOLID,  0, 23204, "Thorium" },
  { 91, "Pa", 7,  0, 8,  4, CAT_ACTINIDE,        PHASE_SOLID,  0, 23104, "Protactinium" },
  { 92, "U",  7,  0, 8,  5, CAT_ACTINIDE,        PHASE_SOLID,  0, 23803, "Uranium" },
  { 93, "Np", 7,  0, 8,  6, CAT_ACTINIDE,        PHASE_SOLID,  1, 23700, "Neptunium" },
  { 94, "Pu", 7,  0, 8,  7, CAT_ACTINIDE,        PHASE_SOLID,  1, 24400, "Plutonium" },
  { 95, "Am", 7,  0, 8,  8, CAT_ACTINIDE,        PHASE_SOLID,  1, 24300, "Americium" },
  { 96, "Cm", 7,  0, 8,  9, CAT_ACTINIDE,        PHASE_SOLID,  1, 24700, "Curium" },
  { 97, "Bk", 7,  0, 8, 10, CAT_ACTINIDE,        PHASE_SOLID,  1, 24700, "Berkelium" },
  { 98, "Cf", 7,  0, 8, 11, CAT_ACTINIDE,        PHASE_SOLID,  1, 25100, "Californium" },
  { 99, "Es", 7,  0, 8, 12, CAT_ACTINIDE,        PHASE_SOLID,  1, 25200, "Einsteinium" },
  {100, "Fm", 7,  0, 8, 13, CAT_ACTINIDE,        PHASE_SOLID,  1, 25700, "Fermium" },
  {101, "Md", 7,  0, 8, 14, CAT_ACTINIDE,        PHASE_SOLID,  1, 25800, "Mendelevium" },
  {102, "No", 7,  0, 8, 15, CAT_ACTINIDE,        PHASE_SOLID,  1, 25900, "Nobelium" },
  {103, "Lr", 7,  0, 8, 16, CAT_ACTINIDE,        PHASE_SOLID,  1, 26600, "Lawrencium" },
  // Period 7 (d/p-block)
  {104, "Rf", 7,  4, 6,  3, CAT_TRANSITION,      PHASE_SOLID,  1, 26700, "Rutherfordium" },
  {105, "Db", 7,  5, 6,  4, CAT_TRANSITION,      PHASE_SOLID,  1, 26800, "Dubnium" },
  {106, "Sg", 7,  6, 6,  5, CAT_TRANSITION,      PHASE_SOLID,  1, 26900, "Seaborgium" },
  {107, "Bh", 7,  7, 6,  6, CAT_TRANSITION,      PHASE_SOLID,  1, 27000, "Bohrium" },
  {108, "Hs", 7,  8, 6,  7, CAT_TRANSITION,      PHASE_SOLID,  1, 27700, "Hassium" },
  {109, "Mt", 7,  9, 6,  8, CAT_TRANSITION,      PHASE_SOLID,  1, 27800, "Meitnerium" },
  {110, "Ds", 7, 10, 6,  9, CAT_TRANSITION,      PHASE_SOLID,  1, 28100, "Darmstadtium" },
  {111, "Rg", 7, 11, 6, 10, CAT_TRANSITION,      PHASE_SOLID,  1, 28200, "Roentgenium" },
  {112, "Cn", 7, 12, 6, 11, CAT_TRANSITION,      PHASE_SOLID,  1, 28500, "Copernicium" },
  {113, "Nh", 7, 13, 6, 12, CAT_POST_TRANSITION, PHASE_SOLID,  1, 28600, "Nihonium" },
  {114, "Fl", 7, 14, 6, 13, CAT_POST_TRANSITION, PHASE_SOLID,  1, 28900, "Flerovium" },
  {115, "Mc", 7, 15, 6, 14, CAT_POST_TRANSITION, PHASE_SOLID,  1, 29000, "Moscovium" },
  {116, "Lv", 7, 16, 6, 15, CAT_POST_TRANSITION, PHASE_SOLID,  1, 29300, "Livermorium" },
  {117, "Ts", 7, 17, 6, 16, CAT_HALOGEN,         PHASE_SOLID,  1, 29400, "Tennessine" },
  {118, "Og", 7, 18, 6, 17, CAT_NOBLE_GAS,       PHASE_SOLID,  1, 29400, "Oganesson" }
};

inline const PeriodicElement& elementAt(int idx) {
  int wrapped = idx % kElementCount;
  if (wrapped < 0) wrapped += kElementCount;
  return kPeriodicElements[wrapped];
}

} // namespace deskflow::chemistry
