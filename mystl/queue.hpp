#ifndef MYSTL_QUEUE_HPP
#define MYSTL_QUEUE_HPP

#include "list.hpp"

namespace mystl {

// 链式队列：复用自编双向链表，队首/队尾操作均为 O(1)。
template <class T>
class Queue {
private:
    List<T> data_;

public:
    Queue() = default;

    void push(const T& value) { data_.push_back(value); }
    void push(T&& value) { data_.push_back(std::move(value)); }

    void pop() { data_.pop_front(); }
    T& front() { return data_.front(); }
    const T& front() const { return data_.front(); }
    T& back() { return data_.back(); }
    const T& back() const { return data_.back(); }
    bool empty() const noexcept { return data_.empty(); }
    std::size_t size() const noexcept { return data_.size(); }
    void clear() noexcept { data_.clear(); }
};

} // namespace mystl

#endif
