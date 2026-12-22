#ifndef JRMS_LINKEDLIST_HPP
#define JRMS_LINKEDLIST_HPP

#include <cstddef>
#include <string>

namespace jrms {

struct Node {
  std::string data;
  Node* next = nullptr;
};

/**
 * Singly linked list implemented without STL containers.
 * Maintains a tail pointer for true O(1) insertion and exact node accounting.
 */
class LinkedList {
 public:
  LinkedList() = default;
  ~LinkedList();

  LinkedList(const LinkedList&) = delete;
  LinkedList& operator=(const LinkedList&) = delete;
  LinkedList(LinkedList&& other) noexcept;
  LinkedList& operator=(LinkedList&& other) noexcept;

  LinkedList clone() const;

  void pushBack(const std::string& value);
  void display() const;
  long long linearSearch(const std::string& keyword) const;
  void bubbleSort();

  const Node* head() const noexcept { return head_; }
  std::size_t size() const noexcept { return size_; }
  std::size_t estimatedBytes() const noexcept { return size_ * sizeof(Node); }

 private:
  void clear() noexcept;

  Node* head_ = nullptr;
  Node* tail_ = nullptr;
  std::size_t size_ = 0;
};

}  // namespace jrms

#endif  // JRMS_LINKEDLIST_HPP
