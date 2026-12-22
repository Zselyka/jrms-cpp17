#ifndef JRMS_ARRAY_HPP
#define JRMS_ARRAY_HPP

#include <cstddef>
#include <string>

namespace jrms {

/**
 * Contiguous heap-backed string array implemented without STL containers.
 * Demonstrates spatial cache locality and explicit Rule-of-Five ownership.
 */
class Array {
 public:
  explicit Array(std::size_t initialCapacity = 128);
  ~Array();

  // Prevent shallow-copy double-free; support safe move semantics.
  Array(const Array&) = delete;
  Array& operator=(const Array&) = delete;
  Array(Array&& other) noexcept;
  Array& operator=(Array&& other) noexcept;

  Array clone() const;

  void pushBack(const std::string& value);
  const std::string& get(std::size_t index) const;
  void set(std::size_t index, const std::string& value);

  std::size_t size() const noexcept { return size_; }
  std::size_t capacity() const noexcept { return capacity_; }
  std::size_t estimatedBytes() const noexcept { return capacity_ * sizeof(std::string); }

  void display() const;
  void bubbleSort();
  void mergeSort();
  long long linearSearch(const std::string& keyword) const;

 private:
  void grow();

  std::string* data_ = nullptr;
  std::size_t capacity_ = 0;
  std::size_t size_ = 0;
};

}  // namespace jrms

#endif  // JRMS_ARRAY_HPP
