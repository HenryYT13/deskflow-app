#include <cassert>
#include <cstdio>
#include <cstring>

#include "DeskFlowKnttFormulas.h"

int main() {
  using namespace deskflow::kntt;

  assert(kFormulaCount == 435);
  assert(kBandCount == 3);
  assert(countForBand(0) == 0);   // K1-K5 placeholder
  assert(countForBand(1) == 435); // K6-K9 integrated
  assert(countForBand(2) == 0);   // K10-K12 placeholder

  assert(countForGrade(6) == 114);
  assert(countForGrade(7) == 74);
  assert(countForGrade(8) == 188);
  assert(countForGrade(9) == 59);

  // Verify Grade 8 subjects include Toán, KHTN, Công nghệ, Tin học
  uint8_t g8Subj[8] = {0};
  int g8Count = subjectsForGrade(8, g8Subj, 8);
  assert(g8Count == 4);
  assert(std::strcmp(subjectShortName(g8Subj[0]), "Toán") == 0);
  assert(std::strcmp(subjectShortName(g8Subj[1]), "KHTN") == 0);
  assert(std::strcmp(subjectShortName(g8Subj[2]), "Công nghệ") == 0);
  assert(std::strcmp(subjectShortName(g8Subj[3]), "Tin học") == 0);

  assert(countForGradeSubject(8, g8Subj[0]) == 76);
  assert(countForGradeSubject(8, g8Subj[1]) == 87);
  assert(countForGradeSubject(8, g8Subj[2]) == 13);
  assert(countForGradeSubject(8, g8Subj[3]) == 12);

  // Every formula in Grade 8 Toán must be reachable
  for (int i = 0; i < 76; ++i) {
    const KnttFormula* f = formulaForGradeSubjectAt(8, g8Subj[0], i);
    assert(f != nullptr);
    assert(f->grade == 8);
    assert(f->title[0] != '\0');
    assert(f->formula[0] != '\0');
  }
  assert(formulaForGradeSubjectAt(8, g8Subj[0], 76) == nullptr);

  // Grades outside K6-K9 return 0 subjects cleanly
  uint8_t g1Subj[4] = {0};
  assert(subjectsForGrade(1, g1Subj, 4) == 0);
  assert(subjectsForGrade(10, g1Subj, 4) == 0);

  std::printf("PASS test_kntt_formulas (435 THCS KNTT formulas + K1-K5/K6-K9/K10-K12 hierarchy verified)\n");
  return 0;
}
