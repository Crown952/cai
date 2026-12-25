#ifndef MYSTL_LIST_HPP
#define MYSTL_LIST_HPP

#include <cstddef>
#include <utility>

namespace mystl {

// 双向链表：节点独立分配，插入/删除不搬移其他节点。
template <class T>
class List {
public:
    struct Node {
        T value;
        Node* prev;
        Node* next;

        explicit Node(const T& v) : value(v), prev(nullptr), next(nullptr) {}
        explicit Node(T&& v) : value(std::move(v)), prev(nullptr), next(nullptr) {}
    };

    class iterator {
        friend class List;
        Node* node_ = nullptr;

    public:
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

        iterator() = default;
        explicit iterator(Node* node) : node_(node) {}

        T& operator*() const { return node_->value; }
        T* operator->() const { return &node_->value; }

        iterator& operator++() {
            node_ = node_->next;
            return *this;
        }

        iterator operator++(int) {
            iterator old(*this);
            ++(*this);
            return old;
        }

        iterator& operator--() {
            node_ = node_->prev;
            return *this;
        }

        bool operator==(const iterator& other) const { return node_ == other.node_; }
        bool operator!=(const iterator& other) const { return node_ != other.node_; }

        Node* node() const { return node_; }
    };

    class const_iterator {
        friend class List;
        const Node* node_ = nullptr;

    public:
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = const T*;
        using reference = const T&;

        const_iterator() = default;
        explicit const_iterator(const Node* node) : node_(node) {}

        const T& operator*() const { return node_->value; }
        const T* operator->() const { return &node_->value; }

        const_iterator& operator++() {
            node_ = node_->next;
            return *this;
        }

        const_iterator& operator--() {
            node_ = node_->prev;
            return *this;
        }

        bool operator==(const const_iterator& other) const { return node_ == other.node_; }
        bool operator!=(const const_iterator& other) const { return node_ != other.node_; }
    };

private:
    Node sentinel_{T()};
    std::size_t size_ = 0;

    void init_sentinel() {
        sentinel_.prev = &sentinel_;
        sentinel_.next = &sentinel_;
    }

    void release() noexcept {
        Node* current = sentinel_.next;
        while (current != &sentinel_) {
            Node* next = current->next;
            delete current;
            current = next;
        }
        init_sentinel();
        size_ = 0;
    }

public:
    List() { init_sentinel(); }

    explicit List(std::size_t count, const T& value = T()) {
        init_sentinel();
        for (std::size_t i = 0; i < count; ++i) {
            push_back(value);
        }
    }

    List(const List& other) {
        init_sentinel();
        for (const T& value : other) {
            push_back(value);
        }
    }

    List(List&& other) noexcept {
        init_sentinel();
        swap(other);
    }

    List& operator=(const List& other) {
        if (this != &other) {
            List copy(other);
            swap(copy);
        }
        return *this;
    }

    List& operator=(List&& other) noexcept {
        if (this != &other) {
            release();
            swap(other);
        }
        return *this;
    }

    ~List() { release(); }

    void swap(List& other) noexcept {
        if (this == &other) {
            return;
        }
        Node* this_first = sentinel_.next;
        Node* this_last = sentinel_.prev;
        Node* other_first = other.sentinel_.next;
        Node* other_last = other.sentinel_.prev;

        if (size_ == 0 && other.size_ == 0) {
            std::swap(size_, other.size_);
            return;
        }
        if (size_ == 0) {
            sentinel_.next = other_first;
            sentinel_.prev = other_last;
            other_first->prev = &sentinel_;
            other_last->next = &sentinel_;
            other.sentinel_.next = &other.sentinel_;
            other.sentinel_.prev = &other.sentinel_;
        } else if (other.size_ == 0) {
            other.sentinel_.next = this_first;
            other.sentinel_.prev = this_last;
            this_first->prev = &other.sentinel_;
            this_last->next = &other.sentinel_;
            sentinel_.next = &sentinel_;
            sentinel_.prev = &sentinel_;
        } else {
            sentinel_.next = other_first;
            sentinel_.prev = other_last;
            other_first->prev = &sentinel_;
            other_last->next = &sentinel_;
            other.sentinel_.next = this_first;
            other.sentinel_.prev = this_last;
            this_first->prev = &other.sentinel_;
            this_last->next = &other.sentinel_;
        }
        std::swap(size_, other.size_);
    }

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }

    iterator begin() { return iterator(sentinel_.next); }
    iterator end() { return iterator(&sentinel_); }
    const_iterator begin() const { return const_iterator(sentinel_.next); }
    const_iterator end() const { return const_iterator(&sentinel_); }
    const_iterator cbegin() const { return const_iterator(sentinel_.next); }
    const_iterator cend() const { return const_iterator(&sentinel_); }

    T& front() { return sentinel_.next->value; }
    const T& front() const { return sentinel_.next->value; }
    T& back() { return sentinel_.prev->value; }
    const T& back() const { return sentinel_.prev->value; }

    void push_back(const T& value) {
        Node* node = new Node(value);
        node->prev = sentinel_.prev;
        node->next = &sentinel_;
        sentinel_.prev->next = node;
        sentinel_.prev = node;
        ++size_;
    }

    void push_back(T&& value) {
        Node* node = new Node(std::move(value));
        node->prev = sentinel_.prev;
        node->next = &sentinel_;
        sentinel_.prev->next = node;
        sentinel_.prev = node;
        ++size_;
    }

    void push_front(const T& value) {
        Node* node = new Node(value);
        node->next = sentinel_.next;
        node->prev = &sentinel_;
        sentinel_.next->prev = node;
        sentinel_.next = node;
        ++size_;
    }

    void push_front(T&& value) {
        Node* node = new Node(std::move(value));
        node->next = sentinel_.next;
        node->prev = &sentinel_;
        sentinel_.next->prev = node;
        sentinel_.next = node;
        ++size_;
    }

    void pop_front() noexcept {
        if (size_ == 0) {
            return;
        }
        Node* node = sentinel_.next;
        sentinel_.next = node->next;
        node->next->prev = &sentinel_;
        delete node;
        --size_;
    }

    void pop_back() noexcept {
        if (size_ == 0) {
            return;
        }
        Node* node = sentinel_.prev;
        sentinel_.prev = node->prev;
        node->prev->next = &sentinel_;
        delete node;
        --size_;
    }

    iterator insert(iterator position, const T& value) {
        Node* next = position.node();
        Node* node = new Node(value);
        node->next = next;
        node->prev = next->prev;
        next->prev->next = node;
        next->prev = node;
        ++size_;
        return iterator(node);
    }

    iterator erase(iterator position) {
        Node* node = position.node();
        if (node == &sentinel_) {
            return end();
        }
        Node* next = node->next;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        delete node;
        --size_;
        return iterator(next);
    }

    void clear() noexcept { release(); }
};

} // namespace mystl

#endif
