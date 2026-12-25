#ifndef MYSTL_AVL_TREE_HPP
#define MYSTL_AVL_TREE_HPP

#include <cstddef>
#include <functional>
#include <utility>

namespace mystl {

// AVL 树：任一节点的平衡因子绝对值不超过 1，插入/删除后旋转恢复平衡。
template <class Key, class Value = Key, class Compare = std::less<Key>>
class AVLTree {
public:
    struct Node {
        Key key;
        Value value;
        Node* left = nullptr;
        Node* right = nullptr;
        int height = 1;

        Node(const Key& k, const Value& v) : key(k), value(v) {}
    };

private:
    Node* root_ = nullptr;
    std::size_t size_ = 0;
    Compare comp_;

    static int h(Node* node) noexcept { return node == nullptr ? 0 : node->height; }

    static void fix(Node* node) noexcept {
        if (node != nullptr) {
            const int lh = h(node->left);
            const int rh = h(node->right);
            node->height = (lh > rh ? lh : rh) + 1;
        }
    }

    static int balance_factor(Node* node) noexcept {
        return node == nullptr ? 0 : h(node->left) - h(node->right);
    }

    static Node* rotate_right(Node* node) {
        Node* left = node->left;
        Node* middle = left->right;
        left->right = node;
        node->left = middle;
        fix(node);
        fix(left);
        return left;
    }

    static Node* rotate_left(Node* node) {
        Node* right = node->right;
        Node* middle = right->left;
        right->left = node;
        node->right = middle;
        fix(node);
        fix(right);
        return right;
    }

    static Node* rebalance(Node* node) {
        if (node == nullptr) {
            return nullptr;
        }
        fix(node);
        const int bf = balance_factor(node);
        if (bf > 1) {
            if (balance_factor(node->left) < 0) {
                node->left = rotate_left(node->left);
            }
            return rotate_right(node);
        }
        if (bf < -1) {
            if (balance_factor(node->right) > 0) {
                node->right = rotate_right(node->right);
            }
            return rotate_left(node);
        }
        return node;
    }

    Node* insert_node(Node* node, const Key& key, const Value& value, bool& inserted) {
        if (node == nullptr) {
            inserted = true;
            ++size_;
            return new Node(key, value);
        }
        if (comp_(key, node->key)) {
            node->left = insert_node(node->left, key, value, inserted);
        } else if (comp_(node->key, key)) {
            node->right = insert_node(node->right, key, value, inserted);
        } else {
            node->value = value;
            return node;
        }
        return rebalance(node);
    }

    static Node* min_node(Node* node) noexcept {
        while (node->left != nullptr) {
            node = node->left;
        }
        return node;
    }

    Node* erase_node(Node* node, const Key& key) {
        if (node == nullptr) {
            return nullptr;
        }
        if (comp_(key, node->key)) {
            node->left = erase_node(node->left, key);
        } else if (comp_(node->key, key)) {
            node->right = erase_node(node->right, key);
        } else {
            if (node->left == nullptr || node->right == nullptr) {
                Node* child = node->left != nullptr ? node->left : node->right;
                delete node;
                --size_;
                return child;
            }
            Node* successor = min_node(node->right);
            node->key = successor->key;
            node->value = successor->value;
            node->right = erase_node(node->right, successor->key);
        }
        return rebalance(node);
    }

    Node* find_node(Node* node, const Key& key) const {
        while (node != nullptr) {
            if (comp_(key, node->key)) {
                node = node->left;
            } else if (comp_(node->key, key)) {
                node = node->right;
            } else {
                return node;
            }
        }
        return nullptr;
    }

    static void destroy(Node* node) noexcept {
        if (node != nullptr) {
            destroy(node->left);
            destroy(node->right);
            delete node;
        }
    }

    template <class F>
    static void inorder_walk(Node* node, F& visit) {
        if (node == nullptr) {
            return;
        }
        inorder_walk(node->left, visit);
        visit(node->key, node->value);
        inorder_walk(node->right, visit);
    }

public:
    AVLTree() = default;
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;
    ~AVLTree() { clear(); }

    bool empty() const noexcept { return root_ == nullptr; }
    std::size_t size() const noexcept { return size_; }
    int height() const noexcept { return h(root_); }

    bool insert(const Key& key, const Value& value) {
        bool inserted = false;
        root_ = insert_node(root_, key, value, inserted);
        return inserted;
    }

    bool contains(const Key& key) const { return find_node(root_, key) != nullptr; }

    Value* find(const Key& key) {
        Node* node = find_node(root_, key);
        return node == nullptr ? nullptr : &node->value;
    }

    const Value* find(const Key& key) const {
        const Node* node = find_node(root_, key);
        return node == nullptr ? nullptr : &node->value;
    }

    bool erase(const Key& key) {
        const std::size_t before = size_;
        root_ = erase_node(root_, key);
        return size_ != before;
    }

    void clear() noexcept {
        destroy(root_);
        root_ = nullptr;
        size_ = 0;
    }

    template <class F>
    void inorder(F visit) const {
        inorder_walk(root_, visit);
    }
};

} // namespace mystl

#endif
