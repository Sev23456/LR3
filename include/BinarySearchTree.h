# pragma once

#include "DynamicArray.h"

#include <concepts>
#include <cstddef>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

template <class K>
concept OrderedKey = requires(const K& first, const K& second) {
    { first < second } -> std::convertible_to<bool>;
};

template <class K, class V = void>
    requires OrderedKey<K>
class BinarySearchTree {
    public:
        struct KeyValue {
            K key;
            V value;
        };
    
    private:
        using Entry = std::conditional_t<std::is_void_v<V>, K, KeyValue>;
        using MapInput = std::conditional_t<std::is_void_v<V>, K, V>;
        struct Node;
        using TreeNode = std::unique_ptr<Node>;

        struct Node {
            explicit Node(const Entry& item) : entry(item) {}

            Entry entry;
            TreeNode left;
            TreeNode right;
        };

        TreeNode root_;
        std::size_t count_ = 0;
        static const K& key_of(const Entry& entry);
        static TreeNode& locate_slot(TreeNode& slot, const K& key);
        static const Node* locate_node(const Node* node, const K& key);
        static TreeNode detach_minimum(TreeNode& subtree);
        static void walk_nodes(const Node* node,
                               const std::function<void(const Entry&)>& visit);
        static void walk_inorder(const Node* node, const std::function<void(const Entry&)>& visit);
    
    public:
        BinarySearchTree() = default;
        BinarySearchTree(const BinarySearchTree&) = delete;
        BinarySearchTree& operator=(const BinarySearchTree&) = delete;
        BinarySearchTree(BinarySearchTree&& other) noexcept;
        BinarySearchTree& operator=(BinarySearchTree&& other) noexcept;
        ~BinarySearchTree() = default;
        void swap(BinarySearchTree& other) noexcept;

        bool insert(const Entry& entry);
        bool remove(const K& key);
        bool contains(const K& key) const;
        const Entry& find(const K& key) const;

        auto& get_value(const K& key) requires (!std::is_void_v<V>);
        std::size_t get_size() const noexcept;

        DynamicArray<Entry> preorder() const;

        void visit_preorder(const std::function<void(const Entry&)>& visit) const;
        
        void visit_inorder(const std::function<void(const Entry&)>& visit) const;


        template <class Output = MapInput>
        auto map(const std::type_identity_t<std::function<Output(const MapInput&)>>& mapper) const 
            requires (!std::is_void_v<V> || std::is_same_v<Output, K>);


        BinarySearchTree where(const std::function<bool(const Entry&)>& predicate) const;

        template <class Output>
        Output reduce(const std::type_identity_t<std::function<Output(const Entry&, Output)>>& reducer, 
                                                Output initial) const;

};

#include "BinarySearchTree.tpp"
