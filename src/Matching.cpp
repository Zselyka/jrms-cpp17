#include "Matching.hpp"

#include <cctype>
#include <string>
#include <unordered_map>

namespace jrms {

namespace {

const std::unordered_map<std::string, int>& keywordWeights() {
  static const std::unordered_map<std::string, int> kWeights = {
      // High-weight domain & multi-word technical phrases (5)
      {"stakeholder management", 5}, {"user stories", 5}, {"product roadmap", 5},
      {"data cleaning", 5},          {"power bi", 5},     {"deep learning", 5},
      {"system design", 5},          {"machine learning", 5}, {"spring boot", 5},
      {"rest apis", 5},              {"computer vision", 5},  {"agile", 5},
      {"sql", 5},                    {"python", 5},       {"scrum", 5},
      {"tableau", 5},                {"excel", 5},        {"reporting", 5},
      {"statistics", 5},             {"nlp", 5},          {"pandas", 5},
      // Core engineering stack terms (4)
      {"cloud", 4},      {"docker", 4},     {"java", 4},       {"git", 4},
      {"keras", 4},      {"mlops", 4},      {"tensorflow", 4}, {"pytorch", 4},
      {"c++", 4},        {"c#", 4},         {"linux", 4},      {"security", 4},
      // Role & contextual pairs (3)
      {"data scientist", 3}, {"data analyst", 3}, {"product manager", 3},
      {"software engineer", 3}, {"engineer", 3},
  };
  return kWeights;
}

bool isWhitespace(char c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

std::string normalizeTechText(const std::string& input) {
  std::string cleaned;
  cleaned.reserve(input.size());
  for (char ch : input) {
    const auto uc = static_cast<unsigned char>(ch);
    if (std::isalnum(uc) || ch == '+' || ch == '#' || ch == '-' || isWhitespace(ch)) {
      cleaned.push_back(static_cast<char>(std::tolower(uc)));
    } else {
      cleaned.push_back(' ');
    }
  }

  std::string collapsed;
  collapsed.reserve(cleaned.size());
  bool prevSpace = true;
  for (char ch : cleaned) {
    if (isWhitespace(ch)) {
      if (!prevSpace) {
        collapsed.push_back(' ');
        prevSpace = true;
      }
    } else {
      collapsed.push_back(ch);
      prevSpace = false;
    }
  }
  if (!collapsed.empty() && collapsed.back() == ' ') {
    collapsed.pop_back();
  }
  return collapsed;
}

int termWeight(const std::string& term) {
  const auto& map = keywordWeights();
  const auto it = map.find(term);
  return it != map.end() ? it->second : 1;
}

}  // namespace

double Matching::computeScore(const std::string& jobRaw, const std::string& resumeRaw) {
  const std::string job = normalizeTechText(jobRaw);
  const std::string cv = normalizeTechText(resumeRaw);
  if (job.empty() || cv.empty()) return 0.0;

  constexpr int kMaxTokens = 512;
  std::string jobTok[kMaxTokens];
  std::string cvTok[kMaxTokens];
  int jN = 0;
  int rN = 0;

  auto tokenize = [](const std::string& s, std::string out[], int& count) {
    count = 0;
    std::size_t i = 0;
    const std::size_t len = s.size();
    while (i < len && count < kMaxTokens) {
      while (i < len && isWhitespace(s[i])) ++i;
      if (i >= len) break;
      std::size_t j = i;
      while (j < len && !isWhitespace(s[j])) ++j;
      if (j - i >= 2) {
        out[count++] = s.substr(i, j - i);
      }
      i = j;
    }
  };

  tokenize(job, jobTok, jN);
  tokenize(cv, cvTok, rN);

  const auto& weights = keywordWeights();
  std::string cvTerms[kMaxTokens];
  int cvT = 0;
  bool usedResume[kMaxTokens] = {false};

  for (int i = 0; i + 1 < rN && cvT < kMaxTokens; ++i) {
    if (usedResume[i] || usedResume[i + 1]) continue;
    const std::string bigram = cvTok[i] + " " + cvTok[i + 1];
    if (weights.find(bigram) != weights.end()) {
      cvTerms[cvT++] = bigram;
      usedResume[i] = usedResume[i + 1] = true;
    }
  }
  for (int i = 0; i < rN && cvT < kMaxTokens; ++i) {
    if (!usedResume[i]) cvTerms[cvT++] = cvTok[i];
  }

  double totalJobWeight = 0.0;
  double matchedWeight = 0.0;
  bool usedJob[kMaxTokens] = {false};

  for (int i = 0; i + 1 < jN; ++i) {
    if (usedJob[i] || usedJob[i + 1]) continue;
    const std::string bigram = jobTok[i] + " " + jobTok[i + 1];
    if (weights.find(bigram) != weights.end()) {
      const int w = termWeight(bigram);
      totalJobWeight += w;
      for (int k = 0; k < cvT; ++k) {
        if (cvTerms[k] == bigram) {
          matchedWeight += w;
          break;
        }
      }
      usedJob[i] = usedJob[i + 1] = true;
    }
  }

  for (int i = 0; i < jN; ++i) {
    if (usedJob[i]) continue;
    const int w = termWeight(jobTok[i]);
    totalJobWeight += w;
    for (int k = 0; k < cvT; ++k) {
      if (cvTerms[k] == jobTok[i]) {
        matchedWeight += w;
        break;
      }
    }
  }

  if (totalJobWeight <= 0.0) return 0.0;
  const double pct = (matchedWeight / totalJobWeight) * 100.0;
  if (pct < 0.0) return 0.0;
  if (pct > 100.0) return 100.0;
  return pct;
}

}  // namespace jrms
