#include <cassert>
#include <cstdio>
#include <cstring>

#include "DeskFlowPeriodicTable.h"

int main() {
  using namespace deskflow::chemistry;

  assert(kElementCount == 118);

  bool occupied[kGridRows][kGridCols];
  std::memset(occupied, 0, sizeof(occupied));

  for (int i = 0; i < kElementCount; ++i) {
    const PeriodicElement& e = kPeriodicElements[i];
    // Contiguous atomic numbers 1..118
    assert(e.z == static_cast<uint8_t>(i + 1));
    assert(e.sym[0] != '\0');
    assert(e.name != nullptr && e.name[0] != '\0');
    assert(e.period >= 1 && e.period <= 7);
    assert(e.row < kGridRows);
    assert(e.col < kGridCols);
    assert(e.cat <= CAT_ACTINIDE);
    assert(e.phase <= PHASE_GAS);
    assert(e.massX100 >= 100);

    // Every single element must have a unique non-overlapping cell in the 18x9 table
    assert(!occupied[e.row][e.col]);
    occupied[e.row][e.col] = true;

    // f-block markers (row 5 col 2, row 6 col 2) stay reserved for * / **
    assert(!(e.row == 5 && e.col == 2));
    assert(!(e.row == 6 && e.col == 2));

    char massBuf[16];
    formatAtomicMass(e, massBuf, sizeof(massBuf));
    assert(massBuf[0] != '\0');
    assert(categoryName(e.cat, true)[0] != '\0');
    assert(categoryName(e.cat, false)[0] != '\0');
    assert(phaseName(e.phase, true)[0] != '\0');
    assert(phaseName(e.phase, false)[0] != '\0');
  }

  // Spot-check key boundary elements
  assert(std::strcmp(elementAt(0).sym, "H") == 0 && elementAt(0).z == 1);
  assert(std::strcmp(elementAt(1).sym, "He") == 0 && elementAt(1).col == 17);
  assert(std::strcmp(elementAt(56).sym, "La") == 0 && elementAt(56).row == 7 && elementAt(56).col == 2);
  assert(std::strcmp(elementAt(70).sym, "Lu") == 0 && elementAt(70).row == 7 && elementAt(70).col == 16);
  assert(std::strcmp(elementAt(88).sym, "Ac") == 0 && elementAt(88).row == 8 && elementAt(88).col == 2);
  assert(std::strcmp(elementAt(102).sym, "Lr") == 0 && elementAt(102).row == 8 && elementAt(102).col == 16);
  assert(std::strcmp(elementAt(117).sym, "Og") == 0 && elementAt(117).z == 118 && elementAt(117).row == 6 && elementAt(117).col == 17);

  // Wrap-around check
  assert(elementAt(-1).z == 118);
  assert(elementAt(118).z == 1);

  std::printf("PASS test_periodic_table (all 118 IUPAC elements verified in 18x9 table)\n");
  return 0;
}
