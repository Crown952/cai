#ifndef MYSTL_SKIP_LIST_HPP
#define MYSTL_SKIP_LIST_HPP

#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>

namespace mystl {

// 跳表：多层有序链表，查找/插入/删除平均 O(log n)。
template <class Key, class Value = Key, class Compare = std::less<Key>>
class SkipList {
public:
    static constexpr int kMaxLevel = 16;

    struct Node {
        Key key;
        Value value;
        int level;
        Node* next[kMaxLevel];

        Node(const Key& k, const Value& v, int lvl) : key(k), value(v), level(lvl) {
            for (int i = 0; i < kMaxLevel; ++i) {
                next[i] = nullptr;
            }
        }
    };

private:
    Node* head_;
    std::size_t size_ = 0;
    int level_;
    std::uint32_t state_ = 0x9e3779b9u;
    Compare comp_;

    int random_level() {
        int level = 1;
        while (level < kMaxLevel) {
            state_ = state_ * 1664525u + 1013904223u;
            if ((state_ & 1u) == 0u) {
                break;
            }
            ++level;
        }
        return level;
    }

public:
    SkipList() : head_(new Node(Key(), Value(), kMaxLevel)), level_(1) {}
    SkipList(const SkipList&) = delete;
    SkipList& operator=(const SkipList&) = delete;

    ~SkipList() {
        clear();
        delete head_;
    }

    bool empty() const noexcept { return size_ == 0; }
    std::size_t size() const noexcept { return size_; }

    Value* find(const Key& key) {
        Node* current = head_;
        for (int i = level_ - 1; i >= 0; --i) {
            while (current->next[i] != nullptr && comp_(current->next[i]->key, key)) {
                current = current->next[i];
            }
        }
        current = current->next[0];
        if (current != nullptr && !comp_(key, current->key) && !comp_(current->key, key)) {
            return &current->value;
        }
        return nullptr;
    }

    const Value* find(const Key& key) const {
        return const_cast<SkipList*>(this)->find(key);
    }

    bool contains(const Key& key) const { return find(key) != nullptr; }

    bool insert(const Key& key, const Value& value) {
        Node* update[kMaxLevel];
        Node* current = head_;
        for (int i = level_ - 1; i >= 0; --i) {
            while (current->next[i] != nullptr && comp_(current->next[i]->key, key)) {
                current = current->next[i];
            }
            update[i] = current;
        }
        current = current->next[0];
        if (current != nullptr && !comp_(key, current->key) && !comp_(current->key, key)) {
            current->value = value;
            return false;
        }
        const int new_level = random_level();
        if (new_level > level_) {
            for (int i = level_; i < new_level; ++i) {
                update[i] = head_;
            }
            level_ = new_level;
        }
        Node* node = new Node(key, value, new_level);
        for (int i = 0; i < new_level; ++i) {
            node->next[i] = update[i]->next[i];
            update[i]->next[i] = node;
        }
        ++size_;
        return true;
    }

    bool erase(const Key& key) {
        Node* update[kMaxLevel];
        Node* current = head_;
        for (int i = level_ - 1; i >= 0; --i) {
            while (current->next[i] != nullptr && comp_(current->next[i]->key, key)) {
                current = current->next[i];
            }
            update[i] = current;
        }
        current = current->next[0];
        if (current == nullptr || comp_(key, current->key) || comp_(current->key, key)) {
            return false;
        }
        for (int i = 0; i < level_; ++i) {
            if (update[i]->next[i] == current) {
                update[i]->next[i] = current->next[i];
            }
        }
        delete current;
        --size_;
        while (level_ > 1 && head_->next[level_ - 1] == nullptr) {
            --level_;
        }
        return true;
    }

    void clear() noexcept {
        Node* current = head_->next[0];
        while (current != nullptr) {
            Node* next = current->next[0];
            delete current;
            current = next;
        }
        for (int i = 0; i < kMaxLevel; ++i) {
            head_->next[i] = nullptr;
        }
        size_ = 0;
        level_ = 1;
    }
};

} // namespace mystl

#endif
