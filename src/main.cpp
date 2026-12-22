#include "Array.hpp"
#include "LinkedList.hpp"
#include "Matching.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <utility>

namespace {

struct RankItem {
  int candidateId = -1;
  double score = -1.0;
  std::string label;
};

struct BenchmarkReport {
  std::size_t jobs = 0;
  std::size_t resumes = 0;
  long long linkedListBubbleUs = 0;
  long long arrayBubbleUs = 0;
  long long arrayMergeUs = 0;
  double cacheSpeedupPct = 0.0;
  double algoSpeedupX = 1.0;
  std::size_t arrayBytes = 0;
  std::size_t listBytes = 0;
};

void printUsage(const char* prog) {
  std::cout << "Usage: " << prog << " [options]\n"
            << "Options:\n"
            << "  --jobs <path>        Path to jobs CSV (default: data/sample_jobs.csv)\n"
            << "  --resumes <path>     Path to resumes CSV (default: data/sample_resumes.csv)\n"
            << "  --out <path>         Path to output rankings CSV (default: top10_per_job.csv)\n"
            << "  --top <n>            Top N candidates per job, 1..50 (default: 10)\n"
            << "  --json-bench <path>  Write machine-readable JSON 3-way benchmark report\n"
            << "  --bench-only         Skip O(J*R) matching CSV export after sort benchmark\n"
            << "  -h, --help           Show this help message\n";
}

void insertTopN(RankItem top[], int topN, const RankItem& item) {
  for (int i = 0; i < topN; ++i) {
    if (item.score > top[i].score) {
      for (int j = topN - 1; j > i; --j) {
        top[j] = top[j - 1];
      }
      top[i] = item;
      return;
    }
  }
}

std::string firstSentence(const std::string& s) {
  const std::size_t pos = s.find('.');
  return pos == std::string::npos ? s : s.substr(0, pos + 1);
}

std::string trimQuotesAndSpace(const std::string& s) {
  std::size_t b = 0;
  std::size_t e = s.size();
  auto isTrim = [](char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '"';
  };
  while (b < e && isTrim(s[b])) ++b;
  while (e > b && isTrim(s[e - 1])) --e;
  return s.substr(b, e - b);
}

std::string stripResumePrefix(const std::string& s) {
  static const std::string kPrefix = "experienced professional skilled in ";
  std::string lower = s;
  for (char& c : lower) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  if (lower.rfind(kPrefix, 0) == 0) {
    return s.substr(kPrefix.size());
  }
  return s;
}

std::string csvEscape(const std::string& s) {
  std::string out;
  out.reserve(s.size() + 2);
  out.push_back('"');
  for (char c : s) {
    if (c == '"') out.push_back('"');
    out.push_back(c);
  }
  out.push_back('"');
  return out;
}

bool loadJobs(const std::string& path, jrms::Array& jobs) {
  std::ifstream file(path);
  if (!file.is_open()) return false;
  std::string line;
  std::getline(file, line);  // skip header
  while (std::getline(file, line)) {
    const std::string cleaned = trimQuotesAndSpace(firstSentence(line));
    if (!cleaned.empty()) jobs.pushBack(cleaned);
  }
  return true;
}

bool loadResumes(const std::string& path, jrms::LinkedList& resumes) {
  std::ifstream file(path);
  if (!file.is_open()) return false;
  std::string line;
  std::getline(file, line);  // skip header
  while (std::getline(file, line)) {
    const std::string cleaned = trimQuotesAndSpace(firstSentence(line));
    if (!cleaned.empty()) resumes.pushBack(stripResumePrefix(cleaned));
  }
  return true;
}

bool verifySortParity(
    const jrms::Array& mergeSorted,
    const jrms::Array& bubbleSorted,
    const jrms::LinkedList& listSorted) {
  if (mergeSorted.size() != bubbleSorted.size() || mergeSorted.size() != listSorted.size()) {
    return false;
  }
  const jrms::Node* cur = listSorted.head();
  for (std::size_t i = 0; i < mergeSorted.size(); ++i) {
    if (cur == nullptr) return false;
    if (mergeSorted.get(i) != bubbleSorted.get(i) || mergeSorted.get(i) != cur->data) {
      return false;
    }
    if (i > 0 && mergeSorted.get(i - 1) > mergeSorted.get(i)) {
      return false;
    }
    cur = cur->next;
  }
  return cur == nullptr;
}

bool writeJsonBenchmark(const std::string& path, const BenchmarkReport& report) {
  std::ofstream out(path);
  if (!out.is_open()) return false;

  const double safeCachePct = std::isfinite(report.cacheSpeedupPct) ? report.cacheSpeedupPct : 0.0;
  const double safeAlgoX = std::isfinite(report.algoSpeedupX) ? report.algoSpeedupX : 1.0;

  out << std::fixed << std::setprecision(2);
  out << "{\n"
      << "  \"jobs\": " << report.jobs << ",\n"
      << "  \"resumes\": " << report.resumes << ",\n"
      << "  \"linked_list_bubble_us\": " << report.linkedListBubbleUs << ",\n"
      << "  \"array_bubble_us\": " << report.arrayBubbleUs << ",\n"
      << "  \"array_merge_us\": " << report.arrayMergeUs << ",\n"
      << "  \"cache_speedup_pct\": " << safeCachePct << ",\n"
      << "  \"algo_speedup_x\": " << safeAlgoX << ",\n"
      << "  \"array_bytes\": " << report.arrayBytes << ",\n"
      << "  \"list_bytes\": " << report.listBytes << "\n"
      << "}\n";
  return out.good();
}

}  // namespace

int main(int argc, char* argv[]) {
  std::string jobsPath = "data/sample_jobs.csv";
  std::string resumesPath = "data/sample_resumes.csv";
  std::string outPath = "top10_per_job.csv";
  std::string jsonBenchPath;
  int topN = 10;
  bool benchOnly = false;

  for (int i = 1; i < argc; ++i) {
    const std::string flag = argv[i];
    if (flag == "--bench-only") {
      benchOnly = true;
    } else if (flag == "--help" || flag == "-h") {
      printUsage(argv[0]);
      return 0;
    } else if (i + 1 < argc) {
      if (flag == "--jobs") {
        jobsPath = argv[++i];
      } else if (flag == "--resumes") {
        resumesPath = argv[++i];
      } else if (flag == "--out") {
        outPath = argv[++i];
      } else if (flag == "--json-bench") {
        jsonBenchPath = argv[++i];
      } else if (flag == "--top") {
        try {
          topN = std::max(1, std::min(50, std::stoi(argv[++i])));
        } catch (const std::exception&) {
          std::cerr << "Error: invalid integer for --top\n";
          return 1;
        }
      } else {
        std::cerr << "Error: unknown argument: " << flag << '\n';
        return 1;
      }
    } else {
      std::cerr << "Error: missing value or unknown flag: " << flag << '\n';
      return 1;
    }
  }

  jrms::Array jobs(256);
  jrms::LinkedList resumes;
  if (!loadJobs(jobsPath, jobs)) {
    std::cerr << "Error: cannot open jobs file: " << jobsPath << '\n';
    return 1;
  }
  if (!loadResumes(resumesPath, resumes)) {
    std::cerr << "Error: cannot open resumes file: " << resumesPath << '\n';
    return 1;
  }

  std::cout << "Loaded jobs: " << jobs.size() << " | Loaded resumes: " << resumes.size() << '\n';

  // Clone identical datasets across all three sort configurations for apples-to-apples timing.
  jrms::LinkedList benchListBubble;
  for (std::size_t i = 0; i < jobs.size(); ++i) {
    benchListBubble.pushBack(jobs.get(i));
  }
  jrms::Array benchArrayBubble = jobs.clone();
  jrms::Array benchArrayMerge = jobs.clone();

  using Clock = std::chrono::steady_clock;

  const auto t0 = Clock::now();
  benchListBubble.bubbleSort();
  const auto t1 = Clock::now();

  const auto t2 = Clock::now();
  benchArrayBubble.bubbleSort();
  const auto t3 = Clock::now();

  const auto t4 = Clock::now();
  benchArrayMerge.mergeSort();
  const auto t5 = Clock::now();

  if (!verifySortParity(benchArrayMerge, benchArrayBubble, benchListBubble)) {
    std::cerr << "Error: 3-way sort parity verification failed!\n";
    return 1;
  }

  const long long listNs =
      std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
  const long long arrayBubbleNs =
      std::chrono::duration_cast<std::chrono::nanoseconds>(t3 - t2).count();
  const long long arrayMergeNs =
      std::chrono::duration_cast<std::chrono::nanoseconds>(t5 - t4).count();

  BenchmarkReport report;
  report.jobs = jobs.size();
  report.resumes = resumes.size();
  report.linkedListBubbleUs = listNs / 1000;
  report.arrayBubbleUs = arrayBubbleNs / 1000;
  report.arrayMergeUs = arrayMergeNs / 1000;
  report.cacheSpeedupPct =
      (listNs > 0)
          ? (static_cast<double>(listNs - arrayBubbleNs) / static_cast<double>(listNs)) * 100.0
          : 0.0;
  report.algoSpeedupX =
      (listNs > 0 && arrayMergeNs > 0)
          ? (static_cast<double>(listNs) / static_cast<double>(arrayMergeNs))
          : 1.0;
  report.arrayBytes = benchArrayMerge.estimatedBytes();
  report.listBytes = benchListBubble.estimatedBytes();

  const auto prevFlags = std::cout.flags();
  const auto prevPrec = std::cout.precision();
  std::cout << "\n=== 3-Way Sort & Cache-Locality Benchmark (N=" << report.jobs << ") ===\n"
            << "LinkedList Bubble Sort O(n^2):    " << report.linkedListBubbleUs << " us\n"
            << "Array Bubble Sort      O(n^2):    " << report.arrayBubbleUs << " us"
            << "  (cache speedup: " << std::fixed << std::setprecision(2)
            << report.cacheSpeedupPct << "%)\n"
            << "Array Merge Sort       O(n log n): " << report.arrayMergeUs << " us"
            << "  (total speedup: " << report.algoSpeedupX << "x)\n"
            << "Array footprint (est.):           " << report.arrayBytes << " bytes\n"
            << "LinkedList footprint (est.):      " << report.listBytes << " bytes\n"
            << "Parity check (all 3 outputs):     PASS\n"
            << "==============================================================\n\n";
  std::cout.flags(prevFlags);
  std::cout.precision(prevPrec);

  if (!jsonBenchPath.empty()) {
    if (!writeJsonBenchmark(jsonBenchPath, report)) {
      std::cerr << "Error: cannot write JSON benchmark file: " << jsonBenchPath << '\n';
      return 1;
    }
    std::cout << "Wrote JSON benchmark report to " << jsonBenchPath << '\n';
  }

  if (benchOnly) {
    return 0;
  }

  // Reuse already-sorted mergeSort output for jobs; sort resumes for deterministic ranking order.
  jobs = std::move(benchArrayMerge);
  resumes.bubbleSort();

  std::ofstream csv(outPath);
  if (!csv.is_open()) {
    std::cerr << "Error: cannot write output CSV: " << outPath << '\n';
    return 1;
  }
  csv << "Job,Rank,Candidate,Score\n";
  csv << std::fixed << std::setprecision(2);

  RankItem top[50];
  for (std::size_t i = 0; i < jobs.size(); ++i) {
    const std::string& job = jobs.get(i);
    for (int k = 0; k < topN; ++k) top[k] = {};

    const jrms::Node* cur = resumes.head();
    int cid = 1;
    while (cur != nullptr) {
      const double score = jrms::Matching::computeScore(job, cur->data);
      insertTopN(top, topN, {cid, score, "Candidate " + std::to_string(cid)});
      cur = cur->next;
      ++cid;
    }

    for (int r = 0; r < topN; ++r) {
      if (top[r].candidateId == -1) break;
      csv << csvEscape(job) << ',' << (r + 1) << ',' << csvEscape(top[r].label) << ','
          << top[r].score << '\n';
    }
  }

  std::cout << "Exported Top-" << topN << " rankings per job to " << outPath << '\n';
  return 0;
}
