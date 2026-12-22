#include "LinkedList.hpp"

#include <iostream>
#include <utility>

namespace jrms {

LinkedList::~LinkedList() {
  clear();
}

LinkedList::LinkedList(LinkedList&& other) noexcept
    : head_(other.head_), tail_(other.tail_), size_(other.size_) {
  other.head_ = nullptr;
  other.tail_ = nullptr;
  other.size_ = 0;
}

LinkedList& LinkedList::operator=(LinkedList&& other) noexcept {
  if (this != &other) {
    clear();
    head_ = other.head_;
    tail_ = other.tail_;
    size_ = other.size_;
    other.head_ = nullptr;
    other.tail_ = nullptr;
    other.size_ = 0;
  }
  return *this;
}

LinkedList LinkedList::clone() const {
  LinkedList copy;
  const Node* current = head_;
  while (current != nullptr) {
    copy.pushBack(current->data);
    current = current->next;
  }
  return copy;
}

void LinkedList::clear() noexcept {
  Node* current = head_;
  while (current != nullptr) {
    Node* next = current->next;
    delete current;
    current = next;
  }
  head_ = nullptr;
  tail_ = nullptr;
  size_ = 0;
}

void LinkedList::pushBack(const std::string& value) {
  auto* node = new Node{value, nullptr};
  if (tail_ == nullptr) {
    head_ = tail_ = node;
  } else {
    tail_->next = node;
    tail_ = node;
  }
  ++size_;
}

void LinkedList::display() const {
  const Node* current = head_;
  std::size_t index = 1;
  while (current != nullptr) {
    std::cout << index++ << ". " << current->data << '\n';
    current = current->next;
  }
}

long long LinkedList::linearSearch(const std::string& keyword) const {
  const Node* current = head_;
  long long index = 0;
  while (current != nullptr) {
    if (current->data.find(keyword) != std::string::npos) {
      return index;
    }
    current = current->next;
    ++index;
  }
  return -1;
}

void LinkedList::bubbleSort() {
  if (head_ == nullptr || head_->next == nullptr) return;
  bool swapped = false;
  do {
    swapped = false;
    Node* current = head_;
    while (current->next != nullptr) {
      if (current->data > current->next->data) {
        std::swap(current->data, current->next->data);
        swapped = true;
      }
      current = current->next;
    }
  } while (swapped);
}

}  // namespace jrms
