#ifndef MYSTL_STACK_HPP
#define MYSTL_STACK_HPP

#include "vector.hpp"

namespace mystl {

// 顺序栈：栈顶位于底层 Vector 的末尾。
template <class T>
class Stack {
private:
    Vector<T> data_;

public:
    Stack() = default;

    void push(const T& value) { data_.push_back(value); }
    void push(T&& value) { data_.push_back(std::move(value)); }

    template <class... Args>
    T& emplace(Args&&... args) {
        return data_.emplace_back(std::forward<Args>(args)...);
    }

    void pop() { data_.pop_back(); }
    T& top() { return data_.back(); }
    const T& top() const { return data_.back(); }
    bool empty() const noexcept { return data_.empty(); }
    std::size_t size() const noexcept { return data_.size(); }
    void clear() noexcept { data_.clear(); }

    const Vector<T>& storage() const noexcept { return data_; }
};

} // namespace mystl

#endif
