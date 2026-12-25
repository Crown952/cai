#ifndef MYSTL_B_TREE_HPP
#define MYSTL_B_TREE_HPP

#include <cstddef>
#include <functional>
#include <utility>

namespace mystl {

// B 树：最小度 DEGREE，每个非根节点至少 DEGREE-1 个关键字，至多 2*DEGREE-1 个。
template <class Key, class Value = Key, int DEGREE = 2, class Compare = std::less<Key>>
class BTree {
public:
    static constexpr int kMaxKeys = 2 * DEGREE - 1;
    static constexpr int kMaxChildren = 2 * DEGREE;

    struct Node {
        bool leaf = true;
        int count = 0;
        Key keys[kMaxKeys];
        Value values[kMaxKeys];
        Node* child[kMaxChildren];

        explicit Node(bool is_leaf) : leaf(is_leaf) {
            for (int i = 0; i < kMaxChildren; ++i) {
                child[i] = nullptr;
            }
        }
    };

private:
    Node* root_ = nullptr;
    std::size_t size_ = 0;
    Compare comp_;

    static void destroy(Node* node) noexcept {
        if (node != nullptr) {
            if (!node->leaf) {
                for (int i = 0; i <= node->count; ++i) {
                    destroy(node->child[i]);
                }
            }
            delete node;
        }
    }

    Value* search(Node* node, const Key& key) {
        int i = 0;
        while (i < node->count && comp_(node->keys[i], key)) {
            ++i;
        }
        if (i < node->count && !comp_(key, node->keys[i]) && !comp_(node->keys[i], key)) {
            return &node->values[i];
        }
        if (node->leaf) {
            return nullptr;
        }
        return search(node->child[i], key);
    }

    void split_child(Node* parent, int index) {
        Node* full = parent->child[index];
        Node* right = new Node(full->leaf);
        right->count = DEGREE - 1;
        for (int j = 0; j < DEGREE - 1; ++j) {
            right->keys[j] = full->keys[j + DEGREE];
            right->values[j] = full->values[j + DEGREE];
        }
        if (!full->leaf) {
            for (int j = 0; j < DEGREE; ++j) {
                right->child[j] = full->child[j + DEGREE];
            }
        }
        full->count = DEGREE - 1;

        for (int j = parent->count; j > index; --j) {
            parent->keys[j] = parent->keys[j - 1];
            parent->values[j] = parent->values[j - 1];
        }
        parent->keys[index] = full->keys[DEGREE - 1];
        parent->values[index] = full->values[DEGREE - 1];
        for (int j = parent->count + 1; j > index; --j) {
            parent->child[j] = parent->child[j - 1];
        }
        parent->child[index + 1] = right;
        ++parent->count;
    }

    void insert_nonfull(Node* node, const Key& key, const Value& value) {
        int i = node->count - 1;
        if (node->leaf) {
            while (i >= 0 && comp_(key, node->keys[i])) {
                node->keys[i + 1] = node->keys[i];
                node->values[i + 1] = node->values[i];
                --i;
            }
            node->keys[i + 1] = key;
            node->values[i + 1] = value;
            ++node->count;
        } else {
            while (i >= 0 && comp_(key, node->keys[i])) {
                --i;
            }
            ++i;
            if (node->child[i]->count == kMaxKeys) {
                split_child(node, i);
                if (comp_(node->keys[i], key)) {
                    ++i;
                }
            }
            insert_nonfull(node->child[i], key, value);
        }
    }

    void borrow_from_prev(Node* node, int index) {
        Node* child = node->child[index];
        Node* sibling = node->child[index - 1];
        for (int i = child->count - 1; i >= 0; --i) {
            child->keys[i + 1] = child->keys[i];
            child->values[i + 1] = child->values[i];
        }
        if (!child->leaf) {
            for (int i = child->count; i >= 0; --i) {
                child->child[i + 1] = child->child[i];
            }
        }
        child->keys[0] = node->keys[index - 1];
        child->values[0] = node->values[index - 1];
        if (!child->leaf) {
            child->child[0] = sibling->child[sibling->count];
        }
        node->keys[index - 1] = sibling->keys[sibling->count - 1];
        node->values[index - 1] = sibling->values[sibling->count - 1];
        ++child->count;
        --sibling->count;
    }

    void borrow_from_next(Node* node, int index) {
        Node* child = node->child[index];
        Node* sibling = node->child[index + 1];
        child->keys[child->count] = node->keys[index];
        child->values[child->count] = node->values[index];
        if (!child->leaf) {
            child->child[child->count + 1] = sibling->child[0];
        }
        node->keys[index] = sibling->keys[0];
        node->values[index] = sibling->values[0];
        for (int i = 1; i < sibling->count; ++i) {
            sibling->keys[i - 1] = sibling->keys[i];
            sibling->values[i - 1] = sibling->values[i];
        }
        if (!sibling->leaf) {
            for (int i = 1; i <= sibling->count; ++i) {
                sibling->child[i - 1] = sibling->child[i];
            }
        }
        ++child->count;
        --sibling->count;
    }

    void merge(Node* node, int index) {
        Node* left = node->child[index];
        Node* right = node->child[index + 1];
        left->keys[left->count] = node->keys[index];
        left->values[left->count] = node->values[index];
        for (int j = 0; j < right->count; ++j) {
            left->keys[j + left->count + 1] = right->keys[j];
            left->values[j + left->count + 1] = right->values[j];
        }
        if (!left->leaf) {
            for (int j = 0; j <= right->count; ++j) {
                left->child[j + left->count + 1] = right->child[j];
            }
        }
        for (int j = index + 1; j < node->count; ++j) {
            node->keys[j - 1] = node->keys[j];
            node->values[j - 1] = node->values[j];
            node->child[j] = node->child[j + 1];
        }
        left->count += right->count + 1;
        node->child[node->count] = nullptr;
        --node->count;
        delete right;
    }

    void fill(Node* node, int index) {
        if (index != 0 && node->child[index - 1]->count >= DEGREE) {
            borrow_from_prev(node, index);
        } else if (index != node->count && node->child[index + 1]->count >= DEGREE) {
            borrow_from_next(node, index);
        } else {
            if (index == node->count) {
                merge(node, index - 1);
            } else {
                merge(node, index);
            }
        }
    }

    bool erase_nonfull(Node* node, const Key& key) {
        int i = 0;
        while (i < node->count && comp_(node->keys[i], key)) {
            ++i;
        }
        if (i < node->count && !comp_(key, node->keys[i]) && !comp_(node->keys[i], key)) {
            if (node->leaf) {
                for (int j = i + 1; j < node->count; ++j) {
                    node->keys[j - 1] = node->keys[j];
                    node->values[j - 1] = node->values[j];
                }
                --node->count;
                return true;
            }
            if (node->child[i]->count >= DEGREE) {
                Node* current = node->child[i];
                while (!current->leaf) {
                    current = current->child[current->count];
                }
                node->keys[i] = current->keys[current->count - 1];
                node->values[i] = current->values[current->count - 1];
                return erase_nonfull(node->child[i], current->keys[current->count - 1]);
            }
            if (node->child[i + 1]->count >= DEGREE) {
                Node* current = node->child[i + 1];
                while (!current->leaf) {
                    current = current->child[0];
                }
                node->keys[i] = current->keys[0];
                node->values[i] = current->values[0];
                return erase_nonfull(node->child[i + 1], current->keys[0]);
            }
            merge(node, i);
            return erase_nonfull(node->child[i], key);
        }
        if (node->leaf) {
            return false;
        }
        if (node->child[i]->count == DEGREE - 1) {
            fill(node, i);
            if (i > node->count) {
                --i;
            }
        }
        return erase_nonfull(node->child[i], key);
    }

    int height_of(Node* node) const noexcept {
        if (node->leaf) {
            return 1;
        }
        return 1 + height_of(node->child[0]);
    }

    template <class F>
    void walk(Node* node, F& visit) const {
        for (int i = 0; i < node->count; ++i) {
            if (!node->leaf) {
                walk(node->child[i], visit);
            }
            visit(node->keys[i], node->values[i]);
        }
        if (!node->leaf) {
            walk(node->child[node->count], visit);
        }
    }

public:
    BTree() : root_(new Node(true)) {}
    BTree(const BTree&) = delete;
    BTree& operator=(const BTree&) = delete;
    ~BTree() { destroy(root_); }

    bool empty() const noexcept { return size_ == 0; }
    std::size_t size() const noexcept { return size_; }
    int height() const noexcept { return height_of(root_); }

    Value* find(const Key& key) { return search(root_, key); }
    const Value* find(const Key& key) const {
        return const_cast<BTree*>(this)->search(root_, key);
    }

    bool contains(const Key& key) const { return find(key) != nullptr; }

    bool insert(const Key& key, const Value& value) {
        Node* node = root_;
        while (true) {
            int i = 0;
            while (i < node->count && comp_(node->keys[i], key)) {
                ++i;
            }
            if (i < node->count && !comp_(key, node->keys[i]) && !comp_(node->keys[i], key)) {
                node->values[i] = value;
                return false;
            }
            if (node->leaf) {
                break;
            }
            node = node->child[i];
        }
        if (root_->count == kMaxKeys) {
            Node* new_root = new Node(false);
            new_root->child[0] = root_;
            split_child(new_root, 0);
            root_ = new_root;
        }
        insert_nonfull(root_, key, value);
        ++size_;
        return true;
    }

    bool erase(const Key& key) {
        if (!contains(key)) {
            return false;
        }
        const bool removed = erase_nonfull(root_, key);
        if (removed) {
            --size_;
            if (root_->count == 0 && !root_->leaf) {
                Node* old = root_;
                root_ = root_->child[0];
                delete old;
            }
        }
        return removed;
    }

    void clear() noexcept {
        destroy(root_);
        root_ = new Node(true);
        size_ = 0;
    }

    template <class F>
    void traverse(F visit) const {
        walk(root_, visit);
    }
};

} // namespace mystl

#endif
