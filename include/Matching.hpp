#ifndef JRMS_MATCHING_HPP
#define JRMS_MATCHING_HPP

#include <string>

namespace jrms {

class Matching {
 public:
  // Returns a normalized [0.0, 100.0] weighted bigram/unigram similarity score.
  static double computeScore(const std::string& jobRaw, const std::string& resumeRaw);
};

}  // namespace jrms

#endif  // JRMS_MATCHING_HPP
