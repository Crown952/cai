#ifndef MYSTL_VECTOR_HPP
#define MYSTL_VECTOR_HPP

#include <cstddef>
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <utility>

namespace mystl {

// 动态顺序表：手写扩容、构造/析构和搬移，对外提供连续存储与随机访问。
template <class T>
class Vector {
public:
    using value_type = T;
    using size_type = std::size_t;
    using iterator = T*;
    using const_iterator = const T*;
    using allocator_type = std::allocator<T>;

private:
    T* data_ = nullptr;
    size_type size_ = 0;
    size_type capacity_ = 0;
    allocator_type alloc_;

    using traits = std::allocator_traits<allocator_type>;

    void destroy_all() noexcept {
        for (size_type i = 0; i < size_; ++i) {
            traits::destroy(alloc_, data_ + i);
        }
    }

    void release() noexcept {
        if (data_ != nullptr) {
            destroy_all();
            traits::deallocate(alloc_, data_, capacity_);
        }
        data_ = nullptr;
        size_ = 0;
        capacity_ = 0;
    }

    void grow(size_type new_capacity) {
        if (new_capacity < size_) {
            new_capacity = size_;
        }
        if (new_capacity == capacity_) {
            return;
        }
        T* fresh = new_capacity == 0 ? nullptr : traits::allocate(alloc_, new_capacity);
        for (size_type i = 0; i < size_; ++i) {
            traits::construct(alloc_, fresh + i, std::move_if_noexcept(data_[i]));
        }
        destroy_all();
        if (data_ != nullptr) {
            traits::deallocate(alloc_, data_, capacity_);
        }
        data_ = fresh;
        capacity_ = new_capacity;
    }

    void ensure_one_more() {
        if (size_ == capacity_) {
            grow(capacity_ == 0 ? 8 : capacity_ * 2);
        }
    }

public:
    Vector() noexcept = default;

    explicit Vector(size_type count) {
        reserve(count);
        for (size_type i = 0; i < count; ++i) {
            traits::construct(alloc_, data_ + i);
            ++size_;
        }
    }

    Vector(size_type count, const T& value) {
        reserve(count);
        for (size_type i = 0; i < count; ++i) {
            traits::construct(alloc_, data_ + i, value);
            ++size_;
        }
    }

    Vector(std::initializer_list<T> values) {
        reserve(values.size());
        for (const T& value : values) {
            emplace_back(value);
        }
    }

    template <class InputIt>
    Vector(InputIt first, InputIt last) {
        for (; first != last; ++first) {
            emplace_back(*first);
        }
    }

    Vector(const Vector& other) {
        reserve(other.size_);
        for (size_type i = 0; i < other.size_; ++i) {
            traits::construct(alloc_, data_ + i, other.data_[i]);
            ++size_;
        }
    }

    Vector(Vector&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    Vector& operator=(const Vector& other) {
        if (this != &other) {
            Vector copy(other);
            swap(copy);
        }
        return *this;
    }

    Vector& operator=(Vector&& other) noexcept {
        if (this != &other) {
            release();
            data_ = other.data_;
            size_ = other.size_;
            capacity_ = other.capacity_;
            other.data_ = nullptr;
            other.size_ = 0;
            other.capacity_ = 0;
        }
        return *this;
    }

    ~Vector() { release(); }

    void swap(Vector& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    size_type size() const noexcept { return size_; }
    size_type capacity() const noexcept { return capacity_; }
    bool empty() const noexcept { return size_ == 0; }

    T* data() noexcept { return data_; }
    const T* data() const noexcept { return data_; }

    iterator begin() noexcept { return data_; }
    iterator end() noexcept { return data_ + size_; }
    const_iterator begin() const noexcept { return data_; }
    const_iterator end() const noexcept { return data_ + size_; }
    const_iterator cbegin() const noexcept { return data_; }
    const_iterator cend() const noexcept { return data_ + size_; }

    T& operator[](size_type index) noexcept { return data_[index]; }
    const T& operator[](size_type index) const noexcept { return data_[index]; }

    T& at(size_type index) {
        if (index >= size_) {
            throw std::out_of_range("mystl::Vector::at");
        }
        return data_[index];
    }

    const T& at(size_type index) const {
        if (index >= size_) {
            throw std::out_of_range("mystl::Vector::at");
        }
        return data_[index];
    }

    T& front() noexcept { return data_[0]; }
    const T& front() const noexcept { return data_[0]; }
    T& back() noexcept { return data_[size_ - 1]; }
    const T& back() const noexcept { return data_[size_ - 1]; }

    void reserve(size_type new_capacity) {
        if (new_capacity > capacity_) {
            grow(new_capacity);
        }
    }

    void shrink_to_fit() {
        if (size_ < capacity_) {
            grow(size_);
        }
    }

    void clear() noexcept {
        destroy_all();
        size_ = 0;
    }

    void resize(size_type count) {
        if (count > size_) {
            reserve(count);
            for (size_type i = size_; i < count; ++i) {
                traits::construct(alloc_, data_ + i);
            }
        } else if (count < size_) {
            for (size_type i = count; i < size_; ++i) {
                traits::destroy(alloc_, data_ + i);
            }
        }
        size_ = count;
    }

    void resize(size_type count, const T& value) {
        if (count > size_) {
            reserve(count);
            for (size_type i = size_; i < count; ++i) {
                traits::construct(alloc_, data_ + i, value);
            }
        } else if (count < size_) {
            for (size_type i = count; i < size_; ++i) {
                traits::destroy(alloc_, data_ + i);
            }
        }
        size_ = count;
    }

    template <class... Args>
    T& emplace_back(Args&&... args) {
        ensure_one_more();
        traits::construct(alloc_, data_ + size_, std::forward<Args>(args)...);
        ++size_;
        return data_[size_ - 1];
    }

    void push_back(const T& value) { emplace_back(value); }
    void push_back(T&& value) { emplace_back(std::move(value)); }

    void pop_back() {
        if (size_ != 0) {
            --size_;
            traits::destroy(alloc_, data_ + size_);
        }
    }

    iterator insert(iterator position, const T& value) {
        const size_type index = static_cast<size_type>(position - begin());
        if (index > size_) {
            throw std::out_of_range("mystl::Vector::insert");
        }
        emplace_back(value);
        for (size_type i = size_ - 1; i > index; --i) {
            data_[i] = std::move(data_[i - 1]);
        }
        data_[index] = value;
        return begin() + index;
    }

    iterator erase(iterator position) {
        const size_type index = static_cast<size_type>(position - begin());
        if (index >= size_) {
            throw std::out_of_range("mystl::Vector::erase");
        }
        for (size_type i = index; i + 1 < size_; ++i) {
            data_[i] = std::move(data_[i + 1]);
        }
        pop_back();
        return begin() + index;
    }

    iterator erase(iterator first, iterator last) {
        const size_type left = static_cast<size_type>(first - begin());
        const size_type right = static_cast<size_type>(last - begin());
        if (left > right || right > size_) {
            throw std::out_of_range("mystl::Vector::erase range");
        }
        const size_type removed = right - left;
        for (size_type i = right; i < size_; ++i) {
            data_[i - removed] = std::move(data_[i]);
        }
        for (size_type i = size_ - removed; i < size_; ++i) {
            traits::destroy(alloc_, data_ + i);
        }
        size_ -= removed;
        return begin() + left;
    }

    void assign(size_type count, const T& value) {
        Vector fresh(count, value);
        swap(fresh);
    }
};

} // namespace mystl

#endif
