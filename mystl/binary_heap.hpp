#ifndef MYSTL_BINARY_HEAP_HPP
#define MYSTL_BINARY_HEAP_HPP

#include <cstddef>
#include <functional>
#include <utility>

#include "vector.hpp"

namespace mystl {

// 完全二叉堆。默认 Compare=std::less，得到大根堆；传入 greater 可得到小根堆。
template <class T, class Compare = std::less<T>>
class BinaryHeap {
private:
    Vector<T> data_;
    Compare comp_;

    void sift_up(std::size_t index) {
        T value = std::move(data_[index]);
        while (index > 0) {
            const std::size_t parent = (index - 1) / 2;
            if (!comp_(data_[parent], value)) {
                break;
            }
            data_[index] = std::move(data_[parent]);
            index = parent;
        }
        data_[index] = std::move(value);
    }

    void sift_down(std::size_t index) {
        const std::size_t n = data_.size();
        T value = std::move(data_[index]);
        while (true) {
            const std::size_t left = index * 2 + 1;
            if (left >= n) {
                break;
            }
            std::size_t chosen = left;
            const std::size_t right = left + 1;
            if (right < n && comp_(data_[left], data_[right])) {
                chosen = right;
            }
            if (!comp_(value, data_[chosen])) {
                break;
            }
            data_[index] = std::move(data_[chosen]);
            index = chosen;
        }
        data_[index] = std::move(value);
    }

public:
    BinaryHeap() = default;
    explicit BinaryHeap(Compare comp) : comp_(std::move(comp)) {}

    bool empty() const noexcept { return data_.empty(); }
    std::size_t size() const noexcept { return data_.size(); }
    void clear() noexcept { data_.clear(); }

    const T& top() const { return data_.front(); }

    void push(const T& value) {
        data_.push_back(value);
        sift_up(data_.size() - 1);
    }

    void push(T&& value) {
        data_.push_back(std::move(value));
        sift_up(data_.size() - 1);
    }

    void pop() {
        if (data_.empty()) {
            return;
        }
        if (data_.size() == 1) {
            data_.pop_back();
            return;
        }
        data_[0] = std::move(data_.back());
        data_.pop_back();
        sift_down(0);
    }

    void pop_to(T& out) {
        if (data_.empty()) {
            return;
        }
        out = std::move(data_.front());
        pop();
    }
};

} // namespace mystl

#endif
