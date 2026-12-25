#ifndef MYSTL_RED_BLACK_TREE_HPP
#define MYSTL_RED_BLACK_TREE_HPP

#include <cstddef>
#include <functional>
#include <utility>

namespace mystl {

// 红黑树：用颜色约束和旋转维持 O(log n) 高度，插入/删除后调用修复过程。
template <class Key, class Value = Key, class Compare = std::less<Key>>
class RedBlackTree {
public:
    enum Color { RED, BLACK };

    struct Node {
        Key key;
        Value value;
        Color color = RED;
        Node* left = nullptr;
        Node* right = nullptr;
        Node* parent = nullptr;

        Node(const Key& k, const Value& v, Color c = RED) : key(k), value(v), color(c) {}
    };

private:
    Node* nil_ = nullptr;
    Node* root_ = nullptr;
    std::size_t size_ = 0;
    Compare comp_;

    Node* make_node(const Key& key, const Value& value, Color color) {
        return new Node(key, value, color);
    }

    void rotate_left(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        if (y->left != nil_) {
            y->left->parent = x;
        }
        y->parent = x->parent;
        if (x->parent == nil_) {
            root_ = y;
        } else if (x == x->parent->left) {
            x->parent->left = y;
        } else {
            x->parent->right = y;
        }
        y->left = x;
        x->parent = y;
    }

    void rotate_right(Node* x) {
        Node* y = x->left;
        x->left = y->right;
        if (y->right != nil_) {
            y->right->parent = x;
        }
        y->parent = x->parent;
        if (x->parent == nil_) {
            root_ = y;
        } else if (x == x->parent->right) {
            x->parent->right = y;
        } else {
            x->parent->left = y;
        }
        y->right = x;
        x->parent = y;
    }

    void insert_fixup(Node* z) {
        while (z->parent->color == RED) {
            if (z->parent == z->parent->parent->left) {
                Node* uncle = z->parent->parent->right;
                if (uncle->color == RED) {
                    z->parent->color = BLACK;
                    uncle->color = BLACK;
                    z->parent->parent->color = RED;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->right) {
                        z = z->parent;
                        rotate_left(z);
                    }
                    z->parent->color = BLACK;
                    z->parent->parent->color = RED;
                    rotate_right(z->parent->parent);
                }
            } else {
                Node* uncle = z->parent->parent->left;
                if (uncle->color == RED) {
                    z->parent->color = BLACK;
                    uncle->color = BLACK;
                    z->parent->parent->color = RED;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->left) {
                        z = z->parent;
                        rotate_right(z);
                    }
                    z->parent->color = BLACK;
                    z->parent->parent->color = RED;
                    rotate_left(z->parent->parent);
                }
            }
        }
        root_->color = BLACK;
    }

    void transplant(Node* u, Node* v) {
        if (u->parent == nil_) {
            root_ = v;
        } else if (u == u->parent->left) {
            u->parent->left = v;
        } else {
            u->parent->right = v;
        }
        v->parent = u->parent;
    }

    Node* minimum(Node* node) const {
        while (node->left != nil_) {
            node = node->left;
        }
        return node;
    }

    void erase_fixup(Node* x) {
        while (x != root_ && x->color == BLACK) {
            if (x == x->parent->left) {
                Node* w = x->parent->right;
                if (w->color == RED) {
                    w->color = BLACK;
                    x->parent->color = RED;
                    rotate_left(x->parent);
                    w = x->parent->right;
                }
                if (w->left->color == BLACK && w->right->color == BLACK) {
                    w->color = RED;
                    x = x->parent;
                } else {
                    if (w->right->color == BLACK) {
                        w->left->color = BLACK;
                        w->color = RED;
                        rotate_right(w);
                        w = x->parent->right;
                    }
                    w->color = x->parent->color;
                    x->parent->color = BLACK;
                    w->right->color = BLACK;
                    rotate_left(x->parent);
                    x = root_;
                }
            } else {
                Node* w = x->parent->left;
                if (w->color == RED) {
                    w->color = BLACK;
                    x->parent->color = RED;
                    rotate_right(x->parent);
                    w = x->parent->left;
                }
                if (w->right->color == BLACK && w->left->color == BLACK) {
                    w->color = RED;
                    x = x->parent;
                } else {
                    if (w->left->color == BLACK) {
                        w->right->color = BLACK;
                        w->color = RED;
                        rotate_left(w);
                        w = x->parent->left;
                    }
                    w->color = x->parent->color;
                    x->parent->color = BLACK;
                    w->left->color = BLACK;
                    rotate_right(x->parent);
                    x = root_;
                }
            }
        }
        x->color = BLACK;
    }

    void destroy(Node* node) noexcept {
        if (node != nil_) {
            destroy(node->left);
            destroy(node->right);
            delete node;
        }
    }

public:
    RedBlackTree() {
        nil_ = new Node(Key(), Value(), BLACK);
        nil_->left = nil_;
        nil_->right = nil_;
        nil_->parent = nil_;
        root_ = nil_;
    }

    RedBlackTree(const RedBlackTree&) = delete;
    RedBlackTree& operator=(const RedBlackTree&) = delete;

    ~RedBlackTree() {
        clear();
        delete nil_;
    }

    bool empty() const noexcept { return root_ == nil_; }
    std::size_t size() const noexcept { return size_; }

    void insert(const Key& key, const Value& value) {
        Node* parent = nil_;
        Node* current = root_;
        while (current != nil_) {
            parent = current;
            if (comp_(key, current->key)) {
                current = current->left;
            } else if (comp_(current->key, key)) {
                current = current->right;
            } else {
                current->value = value;
                return;
            }
        }
        Node* node = make_node(key, value, RED);
        node->parent = parent;
        node->left = nil_;
        node->right = nil_;
        if (parent == nil_) {
            root_ = node;
        } else if (comp_(key, parent->key)) {
            parent->left = node;
        } else {
            parent->right = node;
        }
        ++size_;
        insert_fixup(node);
    }

    Value* find(const Key& key) {
        Node* node = root_;
        while (node != nil_) {
            if (comp_(key, node->key)) {
                node = node->left;
            } else if (comp_(node->key, key)) {
                node = node->right;
            } else {
                return &node->value;
            }
        }
        return nullptr;
    }

    const Value* find(const Key& key) const {
        return const_cast<RedBlackTree*>(this)->find(key);
    }

    bool contains(const Key& key) const { return find(key) != nullptr; }

    bool erase(const Key& key) {
        Node* z = root_;
        while (z != nil_) {
            if (comp_(key, z->key)) {
                z = z->left;
            } else if (comp_(z->key, key)) {
                z = z->right;
            } else {
                break;
            }
        }
        if (z == nil_) {
            return false;
        }
        Node* y = z;
        Color y_color = y->color;
        Node* x = nil_;
        if (z->left == nil_) {
            x = z->right;
            transplant(z, z->right);
        } else if (z->right == nil_) {
            x = z->left;
            transplant(z, z->left);
        } else {
            y = minimum(z->right);
            y_color = y->color;
            x = y->right;
            if (y->parent == z) {
                x->parent = y;
            } else {
                transplant(y, y->right);
                y->right = z->right;
                y->right->parent = y;
            }
            transplant(z, y);
            y->left = z->left;
            y->left->parent = y;
            y->color = z->color;
        }
        delete z;
        --size_;
        if (y_color == BLACK) {
            erase_fixup(x);
        }
        return true;
    }

    void clear() noexcept {
        if (root_ != nil_) {
            destroy(root_);
        }
        root_ = nil_;
        size_ = 0;
    }
};

} // namespace mystl

#endif
