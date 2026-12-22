#include "Array.hpp"
#include "LinkedList.hpp"
#include "Matching.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

int gFailures = 0;
int gAssertions = 0;

void recordFailure(const char* expr, const char* file, int line) {
  ++gFailures;
  std::cerr << "[FAIL] " << file << ':' << line << " -> " << expr << '\n';
}

#define CHECK(expr)                               \
  do {                                            \
    ++gAssertions;                                \
    if (!(expr)) {                                \
      recordFailure(#expr, __FILE__, __LINE__);   \
    }                                             \
  } while (false)

#define CHECK_NEAR(actual, expected, eps)                                  \
  do {                                                                     \
    ++gAssertions;                                                         \
    if (std::fabs((actual) - (expected)) > (eps)) {                        \
      ++gFailures;                                                         \
      std::cerr << "[FAIL] " << __FILE__ << ':' << __LINE__ << " -> "      \
                << #actual << " (" << (actual) << ") != " << (expected)    \
                << " +/- " << (eps) << '\n';                               \
    }                                                                      \
  } while (false)

void testArrayDynamicGrowthAndBounds() {
  jrms::Array arr(2);
  CHECK(arr.size() == 0);
  CHECK(arr.capacity() == 2);

  for (std::size_t i = 0; i < 200; ++i) {
    arr.pushBack("record_" + std::to_string(i));
  }
  CHECK(arr.size() == 200);
  CHECK(arr.capacity() >= 200);
  CHECK(arr.estimatedBytes() == arr.capacity() * sizeof(std::string));
  CHECK(arr.get(0) == "record_0");
  CHECK(arr.get(199) == "record_199");

  arr.set(42, "updated_42");
  CHECK(arr.get(42) == "updated_42");

  bool threwGet = false;
  try {
    (void)arr.get(200);
  } catch (const std::out_of_range&) {
    threwGet = true;
  }
  CHECK(threwGet);

  bool threwSet = false;
  try {
    arr.set(200, "oob");
  } catch (const std::out_of_range&) {
    threwSet = true;
  }
  CHECK(threwSet);
}

void testArrayMoveSemanticsAndClone() {
  jrms::Array original(4);
  original.pushBack("alpha");
  original.pushBack("beta");
  original.pushBack("gamma");

  jrms::Array cloned = original.clone();
  CHECK(cloned.size() == 3);
  cloned.set(0, "delta");
  CHECK(original.get(0) == "alpha");
  CHECK(cloned.get(0) == "delta");

  jrms::Array movedCtor(std::move(original));
  CHECK(movedCtor.size() == 3);
  CHECK(movedCtor.get(2) == "gamma");
  CHECK(original.size() == 0);
  CHECK(original.capacity() == 0);

  // Moved-from Array must remain safely reusable via pushBack().
  original.pushBack("revived");
  CHECK(original.size() == 1);
  CHECK(original.get(0) == "revived");

  jrms::Array movedAssign(2);
  movedAssign.pushBack("placeholder");
  movedAssign = std::move(movedCtor);
  CHECK(movedAssign.size() == 3);
  CHECK(movedAssign.get(1) == "beta");
  CHECK(movedCtor.size() == 0);
  CHECK(movedCtor.capacity() == 0);
}

void testArrayLinearSearch() {
  jrms::Array empty(4);
  CHECK(empty.linearSearch("python") == -1);

  jrms::Array arr(4);
  arr.pushBack("Backend Software Engineer using C++ and Linux");
  arr.pushBack("Data Analyst skilled in SQL and Power BI");
  arr.pushBack("Machine Learning Engineer with PyTorch and Docker");

  CHECK(arr.linearSearch("C++") == 0);
  CHECK(arr.linearSearch("Power BI") == 1);
  CHECK(arr.linearSearch("Docker") == 2);
  CHECK(arr.linearSearch("Kubernetes") == -1);
}

void verifyThreeWayParity(const jrms::Array& seedData) {
  jrms::Array arrBubble = seedData.clone();
  jrms::Array arrMerge = seedData.clone();
  jrms::LinkedList listBubble;
  for (std::size_t i = 0; i < seedData.size(); ++i) {
    listBubble.pushBack(seedData.get(i));
  }

  arrBubble.bubbleSort();
  arrMerge.mergeSort();
  listBubble.bubbleSort();

  CHECK(arrBubble.size() == seedData.size());
  CHECK(arrMerge.size() == seedData.size());
  CHECK(listBubble.size() == seedData.size());

  const jrms::Node* cur = listBubble.head();
  for (std::size_t i = 0; i < arrMerge.size(); ++i) {
    CHECK(cur != nullptr);
    if (cur == nullptr) break;
    CHECK(arrBubble.get(i) == arrMerge.get(i));
    CHECK(arrMerge.get(i) == cur->data);
    if (i > 0) {
      CHECK(arrMerge.get(i - 1) <= arrMerge.get(i));
    }
    cur = cur->next;
  }
  CHECK(cur == nullptr);
}

void testSortEdgeCasesAndParity() {
  // 0 elements
  {
    jrms::Array empty(4);
    verifyThreeWayParity(empty);
  }
  // 1 element
  {
    jrms::Array single(4);
    single.pushBack("solo");
    verifyThreeWayParity(single);
  }
  // 2 reversed elements
  {
    jrms::Array pair(4);
    pair.pushBack("zebra");
    pair.pushBack("apple");
    verifyThreeWayParity(pair);
  }
  // Odd length with duplicates
  {
    jrms::Array odd(8);
    odd.pushBack("delta");
    odd.pushBack("alpha");
    odd.pushBack("charlie");
    odd.pushBack("alpha");
    odd.pushBack("bravo");
    verifyThreeWayParity(odd);
  }
  // Reverse-sorted dataset
  {
    jrms::Array reversed(64);
    for (int i = 50; i >= 1; --i) {
      const std::string padded = (i < 10 ? "0" : "") + std::to_string(i);
      reversed.pushBack("job_" + padded);
    }
    verifyThreeWayParity(reversed);
  }
  // Deterministic pseudo-random 250-element dataset (LCG, zero external deps)
  {
    jrms::Array prngData(256);
    std::uint32_t state = 0x13579BDFu;
    for (std::size_t i = 0; i < 250; ++i) {
      state = state * 1664525u + 1013904223u;
      const std::uint32_t bucket = (state >> 16) % 90u;
      prngData.pushBack("role_" + std::to_string(bucket) + "_item_" + std::to_string(i % 17));
    }
    verifyThreeWayParity(prngData);
  }
}

void testLinkedListTailAppendMoveAndSearch() {
  jrms::LinkedList list;
  CHECK(list.size() == 0);
  CHECK(list.head() == nullptr);
  CHECK(list.estimatedBytes() == 0);
  CHECK(list.linearSearch("sql") == -1);

  for (std::size_t i = 0; i < 100; ++i) {
    list.pushBack("candidate_" + std::to_string(i));
  }
  CHECK(list.size() == 100);
  CHECK(list.estimatedBytes() == 100 * sizeof(jrms::Node));
  CHECK(list.head() != nullptr);
  CHECK(list.head()->data == "candidate_0");
  CHECK(list.linearSearch("candidate_0") == 0);
  CHECK(list.linearSearch("candidate_99") == 99);
  CHECK(list.linearSearch("missing") == -1);

  // Verify exact append order across all 100 nodes
  const jrms::Node* cur = list.head();
  std::size_t idx = 0;
  while (cur != nullptr) {
    CHECK(cur->data == "candidate_" + std::to_string(idx));
    cur = cur->next;
    ++idx;
  }
  CHECK(idx == 100);

  // Move constructor & move assignment
  jrms::LinkedList movedCtor(std::move(list));
  CHECK(movedCtor.size() == 100);
  CHECK(list.size() == 0);
  CHECK(list.head() == nullptr);

  jrms::LinkedList movedAssign;
  movedAssign.pushBack("temp");
  movedAssign = std::move(movedCtor);
  CHECK(movedAssign.size() == 100);
  CHECK(movedCtor.size() == 0);
  CHECK(movedCtor.head() == nullptr);

  // Clone independence
  jrms::LinkedList cloned = movedAssign.clone();
  CHECK(cloned.size() == 100);
  CHECK(cloned.head() != movedAssign.head());
  CHECK(cloned.head()->data == "candidate_0");
}

void testMatchingScoringEdgeCases() {
  // Empty, whitespace-only, punctuation-only, and single-char inputs -> 0.0
  CHECK_NEAR(jrms::Matching::computeScore("", "Python SQL"), 0.0, 1e-6);
  CHECK_NEAR(jrms::Matching::computeScore("Python SQL", ""), 0.0, 1e-6);
  CHECK_NEAR(jrms::Matching::computeScore("   \t\n ", "Python"), 0.0, 1e-6);
  CHECK_NEAR(jrms::Matching::computeScore("!!! @@@", "!!! @@@"), 0.0, 1e-6);
  CHECK_NEAR(jrms::Matching::computeScore("a b c", "a b c"), 0.0, 1e-6);

  // Special technical tokens: C++ and C# must survive normalization
  CHECK_NEAR(jrms::Matching::computeScore("C++ C#", "Experienced with c++ and c#"), 100.0, 1e-6);
  CHECK_NEAR(jrms::Matching::computeScore("C++ C#", "C++ only"), 50.0, 1e-6);
  CHECK_NEAR(jrms::Matching::computeScore("C#", "C#"), 100.0, 1e-6);

  // Bigram vs unigram sensitivity: "machine learning" is a single weight-5 bigram
  CHECK_NEAR(
      jrms::Matching::computeScore("Machine Learning", "Machine Learning"), 100.0, 1e-6);
  CHECK_NEAR(
      jrms::Matching::computeScore("Machine Learning", "Learning Machine"), 0.0, 1e-6);
  CHECK_NEAR(
      jrms::Matching::computeScore("Power BI", "BI Power"), 0.0, 1e-6);

  // Weighted scoring: "python" (5) + "machine learning" (5) -> matching only "python" yields 50.0%
  CHECK_NEAR(
      jrms::Matching::computeScore("Python Machine Learning", "Python"), 50.0, 1e-6);

  // Higher-weight keyword ("python"=5) outweighs lower-weight keyword ("docker"=4)
  const double pythonScore = jrms::Matching::computeScore("Python Docker", "Python");
  const double dockerScore = jrms::Matching::computeScore("Python Docker", "Docker");
  CHECK_NEAR(pythonScore, (5.0 / 9.0) * 100.0, 1e-4);
  CHECK_NEAR(dockerScore, (4.0 / 9.0) * 100.0, 1e-4);
  CHECK(pythonScore > dockerScore);

  // Case-insensitive and punctuation-tolerant match
  CHECK_NEAR(
      jrms::Matching::computeScore("SPRING BOOT, REST APIs, SQL!", "sql; rest apis; spring boot"),
      100.0,
      1e-6);

  // Clamping [0.0, 100.0] even with duplicate tokens and >512 tokens
  std::string repeatedJob;
  std::string repeatedResume;
  for (int i = 0; i < 600; ++i) {
    repeatedJob += "python ";
    repeatedResume += "python ";
  }
  const double clampedScore = jrms::Matching::computeScore(repeatedJob, repeatedResume);
  CHECK(clampedScore >= 0.0 && clampedScore <= 100.0);
  CHECK_NEAR(clampedScore, 100.0, 1e-6);
}

}  // namespace

int main() {
  testArrayDynamicGrowthAndBounds();
  testArrayMoveSemanticsAndClone();
  testArrayLinearSearch();
  testSortEdgeCasesAndParity();
  testLinkedListTailAppendMoveAndSearch();
  testMatchingScoringEdgeCases();

  if (gFailures == 0) {
    std::cout << "ALL JRMS TESTS PASSED (" << gAssertions << " assertions, 0 failures)\n";
    return 0;
  }

  std::cerr << "JRMS TESTS FAILED (" << gFailures << " / " << gAssertions << " assertions failed)\n";
  return 1;
}
