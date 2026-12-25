#ifndef MYSTL_HASH_TABLE_HPP
#define MYSTL_HASH_TABLE_HPP

#include <cstddef>
#include <functional>
#include <utility>

#include "vector.hpp"

namespace mystl {

// 散列表：拉链法解决冲突，装填因子超过 0.75 时按约两倍扩容并重新散列。
template <class Key, class Value, class Hash = std::hash<Key>, class Equal = std::equal_to<Key>>
class HashTable {
private:
    struct Node {
        Key key;
        Value value;
        Node* next = nullptr;

        Node(const Key& k, const Value& v) : key(k), value(v) {}
    };

    Vector<Node*> buckets_;
    std::size_t size_ = 0;
    Hash hash_;
    Equal equal_;

    std::size_t index_of(const Key& key) const noexcept {
        return hash_(key) % buckets_.size();
    }

    void rehash(std::size_t new_count) {
        Vector<Node*> fresh(new_count, nullptr);
        for (std::size_t i = 0; i < buckets_.size(); ++i) {
            Node* node = buckets_[i];
            while (node != nullptr) {
                Node* next = node->next;
                const std::size_t slot = hash_(node->key) % new_count;
                node->next = fresh[slot];
                fresh[slot] = node;
                node = next;
            }
        }
        buckets_.swap(fresh);
    }

public:
    explicit HashTable(std::size_t bucket_count = 16) : buckets_(bucket_count == 0 ? 1 : bucket_count, nullptr) {}

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    ~HashTable() { clear(); }

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    std::size_t bucket_count() const noexcept { return buckets_.size(); }

    double load_factor() const noexcept {
        return static_cast<double>(size_) / static_cast<double>(buckets_.size());
    }

    Value* find(const Key& key) {
        Node* node = buckets_[index_of(key)];
        while (node != nullptr) {
            if (equal_(node->key, key)) {
                return &node->value;
            }
            node = node->next;
        }
        return nullptr;
    }

    const Value* find(const Key& key) const {
        return const_cast<HashTable*>(this)->find(key);
    }

    bool contains(const Key& key) const { return find(key) != nullptr; }

    bool insert(const Key& key, const Value& value) {
        if ((size_ + 1) > static_cast<std::size_t>(buckets_.size() * 0.75)) {
            rehash(buckets_.size() * 2 + 1);
        }
        const std::size_t slot = index_of(key);
        Node* node = buckets_[slot];
        while (node != nullptr) {
            if (equal_(node->key, key)) {
                node->value = value;
                return false;
            }
            node = node->next;
        }
        Node* fresh = new Node(key, value);
        fresh->next = buckets_[slot];
        buckets_[slot] = fresh;
        ++size_;
        return true;
    }

    bool erase(const Key& key) {
        const std::size_t slot = index_of(key);
        Node* current = buckets_[slot];
        Node* previous = nullptr;
        while (current != nullptr) {
            if (equal_(current->key, key)) {
                if (previous == nullptr) {
                    buckets_[slot] = current->next;
                } else {
                    previous->next = current->next;
                }
                delete current;
                --size_;
                return true;
            }
            previous = current;
            current = current->next;
        }
        return false;
    }

    void clear() noexcept {
        for (std::size_t i = 0; i < buckets_.size(); ++i) {
            Node* node = buckets_[i];
            while (node != nullptr) {
                Node* next = node->next;
                delete node;
                node = next;
            }
            buckets_[i] = nullptr;
        }
        size_ = 0;
    }
};

} // namespace mystl

#endif
