
#include "db/bptree.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

using namespace std;

namespace db {

// ============================================================
// Constructor
// ============================================================

BPlusTree::BPlusTree(size_t order)
    : order_(order) {

    if (order_ < 3) {
        throw invalid_argument(
            "B+ Tree order must be at least 3"
        );
    }

    root_ = make_unique<Node>();
}


// ============================================================
// Find Leaf Node
// ============================================================

BPlusTree::Node* BPlusTree::findLeaf(IndexKey key) const {

    Node* current = root_.get();

    while (!current->isLeaf) {

        const size_t index = findChildIndex(
            current,
            key
        );

        current = current->children[index].get();
    }

    return current;
}


// ============================================================
// Find Correct Child Index
// ============================================================

size_t BPlusTree::findChildIndex(
    const Node* node,
    IndexKey key
) const {

    // upper_bound ensures that a key equal to a separator
    // is directed to the child on its right.

    return static_cast<size_t>(
        upper_bound(
            node->keys.begin(),
            node->keys.end(),
            key
        ) - node->keys.begin()
    );
}


// ============================================================
// Insert
// ============================================================

void BPlusTree::insert(
    IndexKey key,
    RecordId recordId
) {

    // First check whether the key already exists.
    Node* leaf = findLeaf(key);

    auto existing = lower_bound(
        leaf->keys.begin(),
        leaf->keys.end(),
        key
    );

    // Duplicate keys update the existing record ID.
    if (
        existing != leaf->keys.end() &&
        *existing == key
    ) {

        const size_t index = static_cast<size_t>(
            existing - leaf->keys.begin()
        );

        leaf->values[index] = recordId;

        return;
    }

    // Insert the new key recursively.
    auto splitResult = insertRecursive(
        root_.get(),
        key,
        recordId
    );

    // If the old root splits, create a new root.
    if (splitResult.has_value()) {

        auto newRoot = make_unique<Node>();

        newRoot->isLeaf = false;

        newRoot->keys.push_back(
            splitResult->promotedKey
        );

        newRoot->children.push_back(
            move(root_)
        );

        newRoot->children.push_back(
            move(splitResult->rightNode)
        );

        root_ = move(newRoot);
    }

    ++size_;
}


// ============================================================
// Recursive Insertion
// ============================================================

optional<BPlusTree::SplitResult>
BPlusTree::insertRecursive(
    Node* node,
    IndexKey key,
    RecordId recordId
) {

    // --------------------------------------------------------
    // Case 1: Leaf Node
    // --------------------------------------------------------

    if (node->isLeaf) {

        auto position = lower_bound(
            node->keys.begin(),
            node->keys.end(),
            key
        );

        const size_t index = static_cast<size_t>(
            position - node->keys.begin()
        );

        // Insert key and corresponding record ID
        // at the same sorted position.
        node->keys.insert(position, key);

        node->values.insert(
            node->values.begin() + index,
            recordId
        );

        // No split required.
        if (node->keys.size() < order_) {
            return nullopt;
        }

        // Split overflowing leaf.
        IndexKey promotedKey;

        unique_ptr<Node> rightNode;

        splitLeaf(
            node,
            promotedKey,
            rightNode
        );

        return SplitResult{
            promotedKey,
            move(rightNode)
        };
    }

    // --------------------------------------------------------
    // Case 2: Internal Node
    // --------------------------------------------------------

    const size_t childIndex = findChildIndex(
        node,
        key
    );

    // Recursively insert into the appropriate child.
    auto splitResult = insertRecursive(
        node->children[childIndex].get(),
        key,
        recordId
    );

    if (!splitResult.has_value()) {
        return nullopt;
    }

    // Insert the promoted separator key.
    node->keys.insert(
        node->keys.begin() + childIndex,
        splitResult->promotedKey
    );

    // Insert the newly created right child.
    node->children.insert(
        node->children.begin() + childIndex + 1,
        move(splitResult->rightNode)
    );

    // No internal split required.
    if (node->keys.size() < order_) {
        return nullopt;
    }

    // Split overflowing internal node.
    IndexKey promotedKey;

    unique_ptr<Node> rightNode;

    splitInternal(
        node,
        promotedKey,
        rightNode
    );

    return SplitResult{
        promotedKey,
        move(rightNode)
    };
}


// ============================================================
// Split Leaf Node
// ============================================================

void BPlusTree::splitLeaf(
    Node* leaf,
    IndexKey& promotedKey,
    unique_ptr<Node>& newNode
) {

    newNode = make_unique<Node>();

    newNode->isLeaf = true;

    const size_t middle =
        leaf->keys.size() / 2;

    // Move the second half of keys to the new leaf.
    newNode->keys.assign(
        leaf->keys.begin() + middle,
        leaf->keys.end()
    );

    // Move corresponding record IDs.
    newNode->values.assign(
        leaf->values.begin() + middle,
        leaf->values.end()
    );

    // Retain the first half in the original leaf.
    leaf->keys.resize(middle);

    leaf->values.resize(middle);

    // Maintain the linked leaf structure.
    newNode->next = leaf->next;

    leaf->next = newNode.get();

    // The first key of the right leaf is promoted.
    promotedKey = newNode->keys.front();
}


// ============================================================
// Split Internal Node
// ============================================================

void BPlusTree::splitInternal(
    Node* node,
    IndexKey& promotedKey,
    unique_ptr<Node>& newNode
) {

    newNode = make_unique<Node>();

    newNode->isLeaf = false;

    const size_t middle =
        node->keys.size() / 2;

    // Middle key moves up to the parent.
    promotedKey = node->keys[middle];

    // Copy keys after the middle key.
    newNode->keys.assign(
        node->keys.begin() + middle + 1,
        node->keys.end()
    );

    // Transfer the corresponding child pointers.
    for (
        size_t i = middle + 1;
        i < node->children.size();
        ++i
    ) {

        newNode->children.push_back(
            move(node->children[i])
        );
    }

    // Retain keys before the middle key.
    node->keys.resize(middle);

    // Retain children corresponding to those keys.
    node->children.resize(middle + 1);
}


// ============================================================
// Search
// ============================================================

optional<RecordId> BPlusTree::search(
    IndexKey key
) const {

    Node* leaf = findLeaf(key);

    auto position = lower_bound(
        leaf->keys.begin(),
        leaf->keys.end(),
        key
    );

    if (
        position == leaf->keys.end() ||
        *position != key
    ) {

        return nullopt;
    }

    const size_t index = static_cast<size_t>(
        position - leaf->keys.begin()
    );

    return leaf->values[index];
}


// ============================================================
// Range Search
// ============================================================

vector<RecordId> BPlusTree::rangeSearch(
    IndexKey startKey,
    IndexKey endKey
) const {

    vector<RecordId> result;

    // Invalid range.
    if (startKey > endKey) {
        return result;
    }

    // Start from the leaf containing startKey.
    Node* current = findLeaf(startKey);

    // Traverse linked leaf nodes.
    while (current != nullptr) {

        for (
            size_t i = 0;
            i < current->keys.size();
            ++i
        ) {

            const IndexKey key = current->keys[i];

            // Range upper boundary reached.
            if (key > endKey) {
                return result;
            }

            if (key >= startKey) {
                result.push_back(
                    current->values[i]
                );
            }
        }

        current = current->next;
    }

    return result;
}


// ============================================================
// Contains
// ============================================================

bool BPlusTree::contains(IndexKey key) const {

    return search(key).has_value();
}


// ============================================================
// Collect Entries
// ============================================================

void BPlusTree::collectEntries(
    const Node* node,
    vector<pair<IndexKey, RecordId>>& entries
) const {

    if (node == nullptr) {
        return;
    }

    // Leaf nodes contain the actual key-value pairs.
    if (node->isLeaf) {

        for (
            size_t i = 0;
            i < node->keys.size();
            ++i
        ) {

            entries.emplace_back(
                node->keys[i],
                node->values[i]
            );
        }

        return;
    }

    // Internal nodes are traversed from left to right.
    for (const auto& child : node->children) {

        collectEntries(
            child.get(),
            entries
        );
    }
}


// ============================================================
// Get All Entries
// ============================================================

vector<pair<IndexKey, RecordId>>
BPlusTree::getAllEntries() const {

    vector<pair<IndexKey, RecordId>> entries;

    collectEntries(
        root_.get(),
        entries
    );

    return entries;
}


// ============================================================
// Rebuild Tree
// ============================================================

void BPlusTree::rebuild(
    const vector<pair<IndexKey, RecordId>>& entries
) {

    root_ = make_unique<Node>();

    size_ = 0;

    // Reinsert entries in sorted order.
    for (const auto& entry : entries) {

        insert(
            entry.first,
            entry.second
        );
    }
}


// ============================================================
// Remove Key
// ============================================================

bool BPlusTree::remove(IndexKey key) {

    // Collect all existing entries in sorted order.
    auto entries = getAllEntries();

    auto position = lower_bound(
        entries.begin(),
        entries.end(),
        key,
        [](const pair<IndexKey, RecordId>& entry,
           IndexKey searchKey) {

            return entry.first < searchKey;
        }
    );

    // Key does not exist.
    if (
        position == entries.end() ||
        position->first != key
    ) {

        return false;
    }

    // Remove the matching entry.
    entries.erase(position);

    // Rebuild the tree without the deleted key.
    rebuild(entries);

    return true;
}


// ============================================================
// Size
// ============================================================

size_t BPlusTree::size() const {

    return size_;
}


// ============================================================
// Empty
// ============================================================

bool BPlusTree::empty() const {

    return size_ == 0;
}


// ============================================================
// Clear
// ============================================================

void BPlusTree::clear() {

    root_ = make_unique<Node>();

    size_ = 0;
}

} // namespace db
