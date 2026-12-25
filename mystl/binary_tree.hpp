#ifndef MYSTL_BINARY_TREE_HPP
#define MYSTL_BINARY_TREE_HPP

#include <cstddef>

#include "vector.hpp"

namespace mystl {

// 二叉树节点及遍历接口。节点由树统一保管，便于堆排序/建 Huffman 树时安全合并。
template <class T>
class BinaryTree {
public:
    struct Node {
        T value;
        Node* left = nullptr;
        Node* right = nullptr;

        explicit Node(const T& v) : value(v) {}
        explicit Node(T&& v) : value(std::move(v)) {}
    };

private:
    Node* root_ = nullptr;
    Vector<Node*> nodes_;

    void release() noexcept {
        for (std::size_t i = 0; i < nodes_.size(); ++i) {
            delete nodes_[i];
        }
        nodes_.clear();
        root_ = nullptr;
    }

public:
    BinaryTree() = default;
    BinaryTree(const BinaryTree&) = delete;
    BinaryTree& operator=(const BinaryTree&) = delete;

    ~BinaryTree() { release(); }

    Node* create_node(const T& value) {
        Node* node = new Node(value);
        nodes_.push_back(node);
        return node;
    }

    Node* create_node(T&& value) {
        Node* node = new Node(std::move(value));
        nodes_.push_back(node);
        return node;
    }

    Node* merge_nodes(Node* left, Node* right, const T& value) {
        Node* node = create_node(value);
        node->left = left;
        node->right = right;
        return node;
    }

    Node* merge_nodes(Node* left, Node* right, T&& value) {
        Node* node = create_node(std::move(value));
        node->left = left;
        node->right = right;
        return node;
    }

    Node* root() const noexcept { return root_; }
    void set_root(Node* node) noexcept { root_ = node; }
    bool empty() const noexcept { return root_ == nullptr; }
    std::size_t node_count() const noexcept { return nodes_.size(); }

    template <class F>
    void preorder(Node* node, F visit) const {
        if (node == nullptr) {
            return;
        }
        visit(node);
        preorder(node->left, visit);
        preorder(node->right, visit);
    }

    template <class F>
    void inorder(Node* node, F visit) const {
        if (node == nullptr) {
            return;
        }
        inorder(node->left, visit);
        visit(node);
        inorder(node->right, visit);
    }

    template <class F>
    void postorder(Node* node, F visit) const {
        if (node == nullptr) {
            return;
        }
        postorder(node->left, visit);
        postorder(node->right, visit);
        visit(node);
    }

    void clear() noexcept { release(); }
};

} // namespace mystl

#endif
