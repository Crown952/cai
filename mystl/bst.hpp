#ifndef MYSTL_BST_HPP
#define MYSTL_BST_HPP

#include <cstddef>
#include <functional>
#include <utility>

namespace mystl {

// 二叉搜索树：左子树键小于根，右子树键大于根。
template <class Key, class Value = Key, class Compare = std::less<Key>>
class BST {
public:
    struct Node {
        Key key;
        Value value;
        Node* left = nullptr;
        Node* right = nullptr;

        Node(const Key& k, const Value& v) : key(k), value(v) {}
        Node(Key&& k, Value&& v) : key(std::move(k)), value(std::move(v)) {}
    };

private:
    Node* root_ = nullptr;
    std::size_t size_ = 0;
    Compare comp_;

    static void destroy(Node* node) noexcept {
        if (node != nullptr) {
            destroy(node->left);
            destroy(node->right);
            delete node;
        }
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
        }
        return node;
    }

    Node* min_node(Node* node) const noexcept {
        while (node != nullptr && node->left != nullptr) {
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
            if (node->left == nullptr) {
                Node* right = node->right;
                delete node;
                --size_;
                return right;
            }
            if (node->right == nullptr) {
                Node* left = node->left;
                delete node;
                --size_;
                return left;
            }
            Node* successor = min_node(node->right);
            node->key = successor->key;
            node->value = successor->value;
            node->right = erase_successor(node->right, successor->key);
        }
        return node;
    }

    Node* erase_successor(Node* node, const Key& key) {
        if (node == nullptr) {
            return nullptr;
        }
        if (comp_(key, node->key)) {
            node->left = erase_successor(node->left, key);
        } else if (comp_(node->key, key)) {
            node->right = erase_successor(node->right, key);
        } else {
            Node* merged = node->left;
            if (merged == nullptr) {
                merged = node->right;
            } else {
                Node* tail = merged;
                while (tail->right != nullptr) {
                    tail = tail->right;
                }
                tail->right = node->right;
            }
            delete node;
            --size_;
            return merged;
        }
        return node;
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

    int height_of(Node* node) const noexcept {
        if (node == nullptr) {
            return 0;
        }
        const int left = height_of(node->left);
        const int right = height_of(node->right);
        return (left > right ? left : right) + 1;
    }

    template <class F>
    void inorder_walk(Node* node, F& visit) const {
        if (node == nullptr) {
            return;
        }
        inorder_walk(node->left, visit);
        visit(node->key, node->value);
        inorder_walk(node->right, visit);
    }

public:
    BST() = default;
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;
    ~BST() { clear(); }

    bool empty() const noexcept { return root_ == nullptr; }
    std::size_t size() const noexcept { return size_; }

    bool insert(const Key& key, const Value& value) {
        bool inserted = false;
        root_ = insert_node(root_, key, value, inserted);
        return inserted;
    }

    bool insert(Key&& key, Value&& value) {
        bool inserted = false;
        root_ = insert_node(root_, std::move(key), std::move(value), inserted);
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

    int height() const noexcept { return height_of(root_); }

    template <class F>
    void inorder(F visit) const {
        inorder_walk(root_, visit);
    }
};

} // namespace mystl

#endif
