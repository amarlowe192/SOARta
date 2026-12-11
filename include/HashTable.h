// HashTable.h
// ---------------------------------------------------------------------------
// WHAT IT IS
//   A hash table from std::string keys to values of type V, using SEPARATE
//   CHAINING: an array of buckets, where each bucket is the head of a
//   hand-written singly linked list ("chain") of the entries that hash there.
//   Hash function: 64-bit FNV-1a. When the load factor (entries / buckets)
//   would exceed maxLoadFactor (default 0.75), the bucket array doubles and
//   every node is relinked into its new bucket ("rehash").
//
// ROLE IN SOARta
//   The task registry (task name -> task index) and the agent registry
//   (agent name -> agent index). It rejects duplicate names and lets the
//   parser resolve "deps=a,b" names to graph vertices quickly.
//
// BIG-O (n = entries, b = buckets, load factor a = n / b <= 0.75)
//   insert / find / contains / remove ... O(1) average (O(1 + a)),
//                                         O(n) worst case (all keys collide)
//   rehash ............................. O(n + b), happens rarely, so insert
//                                         stays O(1) amortized
//   Space: O(n + b)
// ---------------------------------------------------------------------------
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "DynamicArray.h"

template <typename V>
class HashTable {
public:
    explicit HashTable(std::size_t initialBuckets = 8, double maxLoadFactor = 0.75)
        : buckets_(initialBuckets == 0 ? 1 : initialBuckets, nullptr),
          maxLoadFactor_(maxLoadFactor) {}

    ~HashTable() { clear(); }

    // Owning raw node pointers: copying is disabled to keep things simple.
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // Returns false (and changes nothing) if the key is already present.
    bool insert(const std::string& key, const V& value) {
        if (findNode(key) != nullptr) return false;
        if (static_cast<double>(size_ + 1) / buckets_.size() > maxLoadFactor_) {
            rehash(buckets_.size() * 2);
        }
        std::size_t b = indexFor(key, buckets_.size());
        buckets_[b] = new Node{key, value, buckets_[b]};  // push at chain head
        ++size_;
        return true;
    }

    // Returns a pointer to the stored value, or nullptr if the key is absent.
    V* find(const std::string& key) {
        Node* n = findNode(key);
        return n ? &n->value : nullptr;
    }
    const V* find(const std::string& key) const {
        const Node* n = findNode(key);
        return n ? &n->value : nullptr;
    }

    bool contains(const std::string& key) const { return findNode(key) != nullptr; }

    // Unlinks the node using a pointer-to-pointer, so the head of the chain
    // needs no special case.
    bool remove(const std::string& key) {
        Node** link = &buckets_[indexFor(key, buckets_.size())];
        while (*link != nullptr) {
            if ((*link)->key == key) {
                Node* dead = *link;
                *link = dead->next;
                delete dead;
                --size_;
                return true;
            }
            link = &(*link)->next;
        }
        return false;
    }

    void clear() {
        for (std::size_t b = 0; b < buckets_.size(); ++b) {
            Node* n = buckets_[b];
            while (n != nullptr) {
                Node* next = n->next;
                delete n;
                n = next;
            }
            buckets_[b] = nullptr;
        }
        size_ = 0;
    }

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    std::size_t bucketCount() const { return buckets_.size(); }
    double loadFactor() const { return static_cast<double>(size_) / buckets_.size(); }

    // Length of the longest chain (used by tests to observe collisions).
    std::size_t longestChain() const {
        std::size_t best = 0;
        for (std::size_t b = 0; b < buckets_.size(); ++b) {
            std::size_t len = 0;
            for (const Node* n = buckets_[b]; n != nullptr; n = n->next) ++len;
            if (len > best) best = len;
        }
        return best;
    }

    // FNV-1a: xor in each byte, then multiply by a large prime.
    static std::uint64_t hash(const std::string& key) {
        std::uint64_t h = 14695981039346656037ULL;
        for (unsigned char c : key) {
            h ^= c;
            h *= 1099511628211ULL;
        }
        return h;
    }

private:
    struct Node {
        std::string key;
        V value;
        Node* next;
    };

    static std::size_t indexFor(const std::string& key, std::size_t bucketCount) {
        return static_cast<std::size_t>(hash(key) % bucketCount);
    }

    Node* findNode(const std::string& key) const {
        for (Node* n = buckets_[indexFor(key, buckets_.size())]; n != nullptr; n = n->next) {
            if (n->key == key) return n;
        }
        return nullptr;
    }

    // Relinks existing nodes into a bigger bucket array (no node is copied).
    void rehash(std::size_t newBucketCount) {
        DynamicArray<Node*> fresh(newBucketCount, nullptr);
        for (std::size_t b = 0; b < buckets_.size(); ++b) {
            Node* n = buckets_[b];
            while (n != nullptr) {
                Node* next = n->next;
                std::size_t i = indexFor(n->key, newBucketCount);
                n->next = fresh[i];
                fresh[i] = n;
                n = next;
            }
        }
        buckets_.swap(fresh);
    }

    DynamicArray<Node*> buckets_;
    std::size_t size_ = 0;
    double maxLoadFactor_;
};
