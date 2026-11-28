
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace db {

using IndexKey = std::int64_t;
using RecordId = std::uint64_t;

class BPlusTree {
public:
    explicit BPlusTree(std::size_t order = 4);

    BPlusTree(const BPlusTree&) = delete;
    BPlusTree& operator=(const BPlusTree&) = delete;

    void insert(IndexKey key, RecordId recordId);

    std::optional<RecordId> search(IndexKey key) const;

    std::vector<RecordId> rangeSearch(
        IndexKey startKey,
        IndexKey endKey
    ) const;

    bool remove(IndexKey key);

    bool contains(IndexKey key) const;

    std::size_t size() const;

    bool empty() const;

    void clear();

private:
    struct Node {
        bool isLeaf = true;

        // Sorted keys stored in this node.
        std::vector<IndexKey> keys;

        // Child pointers are used by internal nodes.
        std::vector<std::unique_ptr<Node>> children;

        // Record IDs are stored in leaf nodes.
        std::vector<RecordId> values;

        // Linked-list pointer to the next leaf.
        Node* next = nullptr;
    };

    struct SplitResult {
        IndexKey promotedKey;

        std::unique_ptr<Node> rightNode;
    };

    Node* findLeaf(IndexKey key) const;

    std::size_t findChildIndex(
        const Node* node,
        IndexKey key
    ) const;

    std::optional<SplitResult> insertRecursive(
        Node* node,
        IndexKey key,
        RecordId recordId
    );

    void splitLeaf(
        Node* leaf,
        IndexKey& promotedKey,
        std::unique_ptr<Node>& newNode
    );

    void splitInternal(
        Node* node,
        IndexKey& promotedKey,
        std::unique_ptr<Node>& newNode
    );

    void collectEntries(
        const Node* node,
        std::vector<std::pair<IndexKey, RecordId>>& entries
    ) const;

    std::vector<std::pair<IndexKey, RecordId>>
    getAllEntries() const;

    void rebuild(
        const std::vector<std::pair<IndexKey, RecordId>>& entries
    );

    std::unique_ptr<Node> root_;

    // Maximum number of children in an internal node.
    // Therefore, a node can hold at most order - 1 keys.
    std::size_t order_;

    std::size_t size_ = 0;
};

} // namespace db
