#ifndef MYSTL_SPLAY_TREE_HPP
#define MYSTL_SPLAY_TREE_HPP

#include <cstddef>
#include <functional>
#include <utility>

namespace mystl {

// 伸展树：每次查找/插入/删除后把被访问节点旋转到根（或子树根）。
template <class Key, class Value = Key, class Compare = std::less<Key>>
class SplayTree {
public:
    struct Node {
        Key key;
        Value value;
        Node* left = nullptr;
        Node* right = nullptr;
        Node* parent = nullptr;

        Node(const Key& k, const Value& v) : key(k), value(v) {}
    };

private:
    Node* root_ = nullptr;
    std::size_t size_ = 0;
    Compare comp_;

    void replace_child(Node* parent, Node* old_child, Node* new_child) {
        if (parent == nullptr) {
            root_ = new_child;
        } else if (parent->left == old_child) {
            parent->left = new_child;
        } else {
            parent->right = new_child;
        }
        if (new_child != nullptr) {
            new_child->parent = parent;
        }
        if (old_child != nullptr) {
            old_child->parent = nullptr;
        }
    }

    void rotate(Node* node) {
        Node* parent = node->parent;
        Node* grand = parent == nullptr ? nullptr : parent->parent;
        if (parent == nullptr) {
            return;
        }
        if (parent->left == node) {
            Node* middle = node->right;
            replace_child(grand, parent, node);
            node->right = parent;
            parent->parent = node;
            parent->left = middle;
            if (middle != nullptr) {
                middle->parent = parent;
            }
        } else {
            Node* middle = node->left;
            replace_child(grand, parent, node);
            node->left = parent;
            parent->parent = node;
            parent->right = middle;
            if (middle != nullptr) {
                middle->parent = parent;
            }
        }
    }

    void splay(Node* node) {
        if (node == nullptr) {
            return;
        }
        while (node->parent != nullptr) {
            Node* parent = node->parent;
            Node* grand = parent->parent;
            if (grand == nullptr) {
                rotate(node);
            } else if ((parent->left == node) == (grand->left == parent)) {
                rotate(parent);
                rotate(node);
            } else {
                rotate(node);
                rotate(node);
            }
        }
        root_ = node;
    }

    static void destroy(Node* node) noexcept {
        if (node != nullptr) {
            destroy(node->left);
            destroy(node->right);
            delete node;
        }
    }

    Node* find_node(const Key& key) {
        Node* current = root_;
        while (current != nullptr) {
            if (comp_(key, current->key)) {
                current = current->left;
            } else if (comp_(current->key, key)) {
                current = current->right;
            } else {
                return current;
            }
        }
        return nullptr;
    }

public:
    SplayTree() = default;
    SplayTree(const SplayTree&) = delete;
    SplayTree& operator=(const SplayTree&) = delete;
    ~SplayTree() { clear(); }

    bool empty() const noexcept { return root_ == nullptr; }
    std::size_t size() const noexcept { return size_; }

    void insert(const Key& key, const Value& value) {
        if (root_ == nullptr) {
            root_ = new Node(key, value);
            root_->parent = nullptr;
            ++size_;
            return;
        }
        Node* current = root_;
        Node* parent = nullptr;
        while (current != nullptr) {
            parent = current;
            if (comp_(key, current->key)) {
                current = current->left;
            } else if (comp_(current->key, key)) {
                current = current->right;
            } else {
                current->value = value;
                splay(current);
                return;
            }
        }
        Node* node = new Node(key, value);
        node->parent = parent;
        if (comp_(key, parent->key)) {
            parent->left = node;
        } else {
            parent->right = node;
        }
        ++size_;
        splay(node);
    }

    Value* find(const Key& key) {
        Node* node = find_node(key);
        if (node != nullptr) {
            splay(node);
        }
        return node == nullptr ? nullptr : &node->value;
    }

    const Value* find(const Key& key) const {
        return const_cast<SplayTree*>(this)->find(key);
    }

    bool contains(const Key& key) {
        Node* node = find_node(key);
        return node != nullptr;
    }

    bool erase(const Key& key) {
        Node* node = find_node(key);
        if (node == nullptr) {
            return false;
        }
        splay(node);
        Node* left = root_->left;
        Node* right = root_->right;
        delete root_;
        root_ = nullptr;
        --size_;
        if (left != nullptr) {
            left->parent = nullptr;
        }
        if (right != nullptr) {
            right->parent = nullptr;
        }
        if (left == nullptr) {
            root_ = right;
        } else if (right == nullptr) {
            root_ = left;
        } else {
            Node* maximum = left;
            while (maximum->right != nullptr) {
                maximum = maximum->right;
            }
            Node* old_root = root_;
            root_ = left;
            splay(maximum);
            (void)old_root;
            root_->right = right;
            right->parent = root_;
        }
        return true;
    }

    void clear() noexcept {
        destroy(root_);
        root_ = nullptr;
        size_ = 0;
    }
};

} // namespace mystl

#endif
