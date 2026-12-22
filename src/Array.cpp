#include "Array.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace jrms {

Array::Array(std::size_t initialCapacity)
    : data_(nullptr),
      capacity_(initialCapacity > 0 ? initialCapacity : 16),
      size_(0) {
  data_ = new std::string[capacity_];
}

Array::~Array() {
  delete[] data_;
}

Array::Array(Array&& other) noexcept
    : data_(other.data_), capacity_(other.capacity_), size_(other.size_) {
  other.data_ = nullptr;
  other.capacity_ = 0;
  other.size_ = 0;
}

Array& Array::operator=(Array&& other) noexcept {
  if (this != &other) {
    delete[] data_;
    data_ = other.data_;
    capacity_ = other.capacity_;
    size_ = other.size_;
    other.data_ = nullptr;
    other.capacity_ = 0;
    other.size_ = 0;
  }
  return *this;
}

Array Array::clone() const {
  Array copy(size_ > 0 ? size_ : 16);
  for (std::size_t i = 0; i < size_; ++i) {
    copy.pushBack(data_[i]);
  }
  return copy;
}

void Array::grow() {
  const std::size_t nextCapacity = capacity_ == 0 ? 16 : capacity_ * 2;
  auto* nextData = new std::string[nextCapacity];
  for (std::size_t i = 0; i < size_; ++i) {
    nextData[i] = std::move(data_[i]);
  }
  delete[] data_;
  data_ = nextData;
  capacity_ = nextCapacity;
}

void Array::pushBack(const std::string& value) {
  if (size_ >= capacity_) {
    grow();
  }
  data_[size_++] = value;
}

const std::string& Array::get(std::size_t index) const {
  if (index >= size_) {
    throw std::out_of_range("Array index out of bounds");
  }
  return data_[index];
}

void Array::set(std::size_t index, const std::string& value) {
  if (index >= size_) {
    throw std::out_of_range("Array index out of bounds");
  }
  data_[index] = value;
}

void Array::display() const {
  for (std::size_t i = 0; i < size_; ++i) {
    std::cout << (i + 1) << ". " << data_[i] << '\n';
  }
}

void Array::bubbleSort() {
  if (size_ < 2) return;
  for (std::size_t i = 0; i + 1 < size_; ++i) {
    bool swapped = false;
    for (std::size_t j = 0; j + 1 < size_ - i; ++j) {
      if (data_[j] > data_[j + 1]) {
        std::swap(data_[j], data_[j + 1]);
        swapped = true;
      }
    }
    if (!swapped) break;
  }
}

void Array::mergeSort() {
  if (size_ < 2) return;

  // Manually managed contiguous scratch buffer (zero STL containers).
  struct ScratchBuffer {
    std::string* ptr;
    explicit ScratchBuffer(std::size_t count) : ptr(new std::string[count]) {}
    ~ScratchBuffer() { delete[] ptr; }
    ScratchBuffer(const ScratchBuffer&) = delete;
    ScratchBuffer& operator=(const ScratchBuffer&) = delete;
  };

  ScratchBuffer scratch(size_);
  std::string* src = data_;
  std::string* dst = scratch.ptr;

  // Iterative bottom-up stable merge sort: O(n log n) worst-case time, O(n) scratch space.
  for (std::size_t width = 1; width < size_; width *= 2) {
    for (std::size_t left = 0; left < size_; left += 2 * width) {
      const std::size_t mid = std::min(left + width, size_);
      const std::size_t right = std::min(left + 2 * width, size_);

      std::size_t i = left;
      std::size_t j = mid;
      std::size_t k = left;

      while (i < mid && j < right) {
        if (src[i] <= src[j]) {
          dst[k++] = std::move(src[i++]);
        } else {
          dst[k++] = std::move(src[j++]);
        }
      }
      while (i < mid) {
        dst[k++] = std::move(src[i++]);
      }
      while (j < right) {
        dst[k++] = std::move(src[j++]);
      }
    }
    std::swap(src, dst);
  }

  if (src != data_) {
    for (std::size_t i = 0; i < size_; ++i) {
      data_[i] = std::move(src[i]);
    }
  }
}

long long Array::linearSearch(const std::string& keyword) const {
  for (std::size_t i = 0; i < size_; ++i) {
    if (data_[i].find(keyword) != std::string::npos) {
      return static_cast<long long>(i);
    }
  }
  return -1;
}

}  // namespace jrms
