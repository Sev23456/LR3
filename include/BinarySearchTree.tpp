#pragma once

#include "BinarySearchTree.h"

#include <stdexcept>

template <class K, class V>
    requires OrderedKey<K>
BinarySearchTree<K, V>::BinarySearchTree(BinarySearchTree&& other) noexcept {
    swap(other);
}

template <class K, class V>
    requires OrderedKey<K>
BinarySearchTree<K, V>& BinarySearchTree<K, V>::operator=(BinarySearchTree&& other) noexcept {
    if (this != &other) {
        BinarySearchTree replacement(std::move(other));
        swap(replacement);
    }
    return *this;
}

template <class K, class V>
    requires OrderedKey<K>
const K& BinarySearchTree<K, V>::key_of(const Entry& entry) {
    if constexpr (std::is_void_v<V>) {
        return entry;
    } else {
        return entry.key;
    }
}

template <class K, class V>
    requires OrderedKey<K>
const typename BinarySearchTree<K, V>::Node*
BinarySearchTree<K, V>::locate_node(const Node* node, const K& key) {
    if (!node) return nullptr;
    const K& current_key = key_of(node->entry);
    if (key < current_key) return locate_node(node->left.get(), key);
    if (current_key < key) return locate_node(node->right.get(), key);
    return node;
}

template <class K, class V>
    requires OrderedKey<K>
typename BinarySearchTree<K, V>::TreeNode&
BinarySearchTree<K, V>::locate_slot(TreeNode& slot, const K& key) {
    if (!slot) return slot;
    const K& current_key = key_of(slot->entry);
    if (key < current_key) return locate_slot(slot->left, key);
    if (current_key < key) return locate_slot(slot->right, key);
    return slot;
}

template <class K, class V>
    requires OrderedKey<K>
bool BinarySearchTree<K, V>::insert(const Entry& entry) {
    TreeNode& slot = locate_slot(root_, key_of(entry));
    if (slot) return false;

    slot = std::make_unique<Node>(entry);
    ++count_;
    return true;
}

template <class K, class V>
    requires OrderedKey<K>
typename BinarySearchTree<K, V>::TreeNode
BinarySearchTree<K, V>::detach_minimum(TreeNode& subtree) {
    if (subtree->left) return detach_minimum(subtree->left);

    TreeNode minimum = std::move(subtree);
    subtree = std::move(minimum->right);
    return minimum;
}

template <class K, class V>
    requires OrderedKey<K>
void BinarySearchTree<K, V>::walk_inorder(const Node* node,
    const std::function<void(const Entry&)>& visit) {
        
        if (!node) return;

        walk_inorder(node->left.get(), visit);
        visit(node->entry);
        walk_inorder(node->right.get(), visit);
}

template <class K, class V>
    requires OrderedKey<K>
void BinarySearchTree<K, V>::visit_inorder( const std::function<void(const Entry&)>& visit) const {
    walk_inorder(root_.get(), visit);
}

template <class K, class V>
    requires OrderedKey<K>
bool BinarySearchTree<K, V>::remove(const K& key) {
    TreeNode& slot = locate_slot(root_, key);
    if (!slot) return false;

    TreeNode removed = std::move(slot);

    if (!removed->left) {
        slot = std::move(removed->right);
    } else if (!removed->right) {
        slot = std::move(removed->left);
    } else {
        slot = detach_minimum(removed->right);
        slot->left = std::move(removed->left);
        slot->right = std::move(removed->right);
    }

    --count_;
    return true;
}

template <class K, class V>
    requires OrderedKey<K>
bool BinarySearchTree<K, V>::contains(const K& key) const {
    return locate_node(root_.get(), key) != nullptr;
}

template <class K, class V>
    requires OrderedKey<K>
const typename BinarySearchTree<K, V>::Entry&
BinarySearchTree<K, V>::find(const K& key) const {
    const Node* found = locate_node(root_.get(), key);
    if (!found) throw std::out_of_range("Key not found");
    return found->entry;
}

template <class K, class V>
    requires OrderedKey<K>
auto& BinarySearchTree<K, V>::get_value(const K& key) requires (!std::is_void_v<V>) {
    TreeNode& found = locate_slot(root_, key);
    if (!found) throw std::out_of_range("Key not found");
    return found->entry.value;
}

template <class K, class V>
    requires OrderedKey<K>
std::size_t BinarySearchTree<K, V>::get_size() const noexcept {
    return count_;
}

template <class K, class V>
    requires OrderedKey<K>
void BinarySearchTree<K, V>::walk_nodes(const Node* node,
    const std::function<void(const Entry&)>& visit) {
    if (!node) return;

    visit(node->entry);
    walk_nodes(node->left.get(), visit);
    walk_nodes(node->right.get(), visit);
}

template <class K, class V>
    requires OrderedKey<K>
void BinarySearchTree<K, V>::visit_preorder(const std::function<void(const Entry&)>& visit) const {
    walk_nodes(root_.get(), visit);
}

template <class K, class V>
    requires OrderedKey<K>
DynamicArray<typename BinarySearchTree<K, V>::Entry> BinarySearchTree<K, V>::preorder() const {
    DynamicArray<Entry> result(count_);
    std::size_t index = 0;
    visit_preorder([&result, &index](const Entry& entry) {
        result.set(index++, entry);
    });
    return result;
}

template <class K, class V>
    requires OrderedKey<K>
template <class Output>
auto BinarySearchTree<K, V>::map(const std::type_identity_t<std::function<Output(const MapInput&)>>& mapper) const
    requires (!std::is_void_v<V> || std::is_same_v<Output, K>) {
    if constexpr (std::is_void_v<V>) {
        BinarySearchTree result;
        visit_preorder([&result, &mapper](const Entry& entry) {
            result.insert(mapper(entry));
        });
        return result;
    } else {
        BinarySearchTree<K, Output> result;
        visit_preorder([&result, &mapper](const Entry& entry) {
            result.insert({entry.key, mapper(entry.value)});
        });
        return result;
    }
}

template <class K, class V>
    requires OrderedKey<K>
BinarySearchTree<K, V> BinarySearchTree<K, V>::where(const std::function<bool(const Entry&)>& predicate) const {
    BinarySearchTree result;
    visit_preorder([&result, &predicate](const Entry& entry) {
        if (predicate(entry)) {
            result.insert(entry);
        }
    });
    return result;
}

template <class K, class V>
    requires OrderedKey<K>
template <class Accumulator>
Accumulator BinarySearchTree<K, V>::reduce(
    const std::type_identity_t<std::function<Accumulator(const Entry&, Accumulator)>>& reducer,
    Accumulator initial) const {
    visit_preorder([&initial, &reducer](const Entry& entry) {
        initial = reducer(entry, std::move(initial));
    });
    return initial;
}

template <class K, class V>
    requires OrderedKey<K>
void BinarySearchTree<K, V>::swap(BinarySearchTree& other) noexcept {
    root_.swap(other.root_);
    std::swap(count_, other.count_);
}
