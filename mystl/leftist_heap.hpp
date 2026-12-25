#ifndef MYSTL_LEFTIST_HEAP_HPP
#define MYSTL_LEFTIST_HEAP_HPP

#include <cstddef>
#include <functional>
#include <utility>

namespace mystl {

// 左式堆：左子节点零路径长不小于右子节点，合并操作为 O(log n)。
template <class T, class Compare = std::less<T>>
class LeftistHeap {
public:
    struct Node {
        T value;
        Node* left = nullptr;
        Node* right = nullptr;
        int npl = 0;

        explicit Node(const T& v) : value(v) {}
        explicit Node(T&& v) : value(std::move(v)) {}
    };

private:
    Node* root_ = nullptr;
    std::size_t size_ = 0;
    Compare comp_;

    static int npl(Node* node) noexcept { return node == nullptr ? -1 : node->npl; }

    static void update(Node* node) noexcept {
        if (node != nullptr) {
            node->npl = npl(node->right) + 1;
        }
    }

    Node* meld(Node* a, Node* b) {
        if (a == nullptr) {
            return b;
        }
        if (b == nullptr) {
            return a;
        }
        if (comp_(a->value, b->value)) {
            std::swap(a, b);
        }
        a->right = meld(a->right, b);
        if (npl(a->left) < npl(a->right)) {
            std::swap(a->left, a->right);
        }
        update(a);
        return a;
    }

    static void destroy(Node* node) noexcept {
        if (node == nullptr) {
            return;
        }
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    LeftistHeap() = default;
    explicit LeftistHeap(Compare comp) : comp_(std::move(comp)) {}
    LeftistHeap(const LeftistHeap&) = delete;
    LeftistHeap& operator=(const LeftistHeap&) = delete;

    ~LeftistHeap() { clear(); }

    bool empty() const noexcept { return root_ == nullptr; }
    std::size_t size() const noexcept { return size_; }
    const T& top() const { return root_->value; }

    void push(const T& value) {
        root_ = meld(root_, new Node(value));
        ++size_;
    }

    void push(T&& value) {
        root_ = meld(root_, new Node(std::move(value)));
        ++size_;
    }

    void pop() {
        if (root_ == nullptr) {
            return;
        }
        Node* old = root_;
        root_ = meld(root_->left, root_->right);
        delete old;
        --size_;
    }

    void clear() noexcept {
        destroy(root_);
        root_ = nullptr;
        size_ = 0;
    }
};

} // namespace mystl

#endif
