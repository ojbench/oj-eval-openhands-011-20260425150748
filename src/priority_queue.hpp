#ifndef SJTU_PRIORITY_QUEUE_HPP
#define SJTU_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include "exceptions.hpp"

namespace sjtu {

template<typename T, class Compare = std::less<T>>
class priority_queue {
private:
    struct Node {
        T value;
        int dist;
        Node* left;
        Node* right;

        Node(const T& val) : value(val), dist(0), left(nullptr), right(nullptr) {}
        Node(const T& val, Node* l, Node* r) : value(val), dist(0), left(l), right(r) {}
    };

    Node* root;
    Compare cmp;
    size_t count;

    // Copy a tree recursively
    Node* copyTree(Node* node) {
        if (!node) return nullptr;
        Node* newNode = new Node(node->value);
        newNode->left = copyTree(node->left);
        newNode->right = copyTree(node->right);
        newNode->dist = node->dist;
        return newNode;
    }

    // Destroy a tree recursively
    void destroyTree(Node* node) {
        if (!node) return;
        destroyTree(node->left);
        destroyTree(node->right);
        delete node;
    }

    // Merge two heaps with exception safety
    Node* merge(Node* a, Node* b) {
        if (!a) return b;
        if (!b) return a;

        // Make sure a has higher priority (larger value)
        try {
            if (cmp(a->value, b->value)) {
                std::swap(a, b);
            }
        } catch (...) {
            throw sjtu::runtime_error();
        }

        // We need to be careful about exception safety during the recursive merge
        // If an exception occurs, we need to ensure the original trees are not modified
        // Since we're using a recursive approach, we need to handle exceptions in the recursion
        Node* newRight = nullptr;
        try {
            newRight = merge(a->right, b);
        } catch (...) {
            // If exception occurs during the recursive merge, we need to throw runtime_error
            // The original trees are still intact since we haven't modified them yet
            throw sjtu::runtime_error();
        }

        // Now we can safely modify a's structure
        try {
            if (!a->left || (a->left->dist < newRight->dist)) {
                a->right = a->left;
                a->left = newRight;
            } else {
                a->right = newRight;
            }

            // Update dist
            a->dist = a->right ? a->right->dist + 1 : 1;
            return a;
        } catch (...) {
            throw sjtu::runtime_error();
        }
    }

public:
    /**
     * @brief default constructor
     */
    priority_queue() : root(nullptr), cmp(Compare()), count(0) {}

    /**
     * @brief copy constructor
     * @param other the priority_queue to be copied
     */
    priority_queue(const priority_queue &other) : root(nullptr), cmp(other.cmp), count(other.count) {
        try {
            root = copyTree(other.root);
        } catch (...) {
            // If exception occurs during copy, clean up and re-throw
            root = nullptr;
            throw;
        }
    }

    /**
     * @brief deconstructor
     */
    ~priority_queue() {
        destroyTree(root);
    }

    /**
     * @brief Assignment operator
     * @param other the priority_queue to be assigned from
     * @return a reference to this priority_queue after assignment
     */
    priority_queue &operator=(const priority_queue &other) {
        if (this != &other) {
            // Save current state
            Node* oldRoot = root;
            size_t oldCount = count;
            Compare oldCmp = cmp;
            
            try {
                // Attempt to copy the new tree
                Node* newRoot = copyTree(other.root);
                
                // If successful, destroy old tree and update
                destroyTree(oldRoot);
                root = newRoot;
                cmp = other.cmp;
                count = other.count;
            } catch (...) {
                // If exception occurs, restore original state
                root = oldRoot;
                count = oldCount;
                cmp = oldCmp;
                throw;
            }
        }
        return *this;
    }

    /**
     * @brief get the top element of the priority queue.
     * @return a reference of the top element.
     * @throws container_is_empty if empty() returns true
     */
    const T & top() const {
        if (empty()) {
            throw container_is_empty();
        }
        return root->value;
    }

    /**
     * @brief push new element to the priority queue.
     * @param e the element to be pushed
     */
    void push(const T &e) {
        Node* newNode = new Node(e);
        Node* oldRoot = root;
        size_t oldCount = count;
        
        try {
            root = merge(root, newNode);
            count++;
        } catch (...) {
            // If exception occurs, restore original state
            root = oldRoot;
            count = oldCount;
            delete newNode;
            throw sjtu::runtime_error();
        }
    }

    /**
     * @brief delete the top element from the priority queue.
     * @throws container_is_empty if empty() returns true
     */
    void pop() {
        if (empty()) {
            throw container_is_empty();
        }
        
        Node* oldRoot = root;
        Node* oldLeft = root->left;
        Node* oldRight = root->right;
        size_t oldCount = count;
        
        try {
            root = merge(root->left, root->right);
            count--;
            delete oldRoot;
        } catch (...) {
            // If exception occurs during merge, restore original state
            root = oldRoot;
            root->left = oldLeft;
            root->right = oldRight;
            count = oldCount;
            throw sjtu::runtime_error();
        }
    }

    /**
     * @brief return the number of elements in the priority queue.
     * @return the number of elements.
     */
    size_t size() const {
        return count;
    }

    /**
     * @brief check if the container is empty.
     * @return true if it is empty, false otherwise.
     */
    bool empty() const {
        return root == nullptr;
    }

    /**
     * @brief merge another priority_queue into this one.
     * The other priority_queue will be cleared after merging.
     * The complexity is at most O(logn).
     * @param other the priority_queue to be merged.
     */
    void merge(priority_queue &other) {
        if (this == &other) return;
        
        // Handle empty queues
        if (other.empty()) return;
        if (empty()) {
            root = other.root;
            count = other.count;
            other.root = nullptr;
            other.count = 0;
            return;
        }
        
        // Save original state for rollback
        Node* oldRoot = root;
        size_t oldCount = count;
        Node* otherRoot = other.root;
        size_t otherCount = other.count;
        
        try {
            // Perform the merge
            root = merge(root, other.root);
            count += other.count;
            
            // Clear the other queue only after successful merge
            other.root = nullptr;
            other.count = 0;
        } catch (...) {
            // If exception occurs, restore original state of both queues
            root = oldRoot;
            count = oldCount;
            other.root = otherRoot;
            other.count = otherCount;
            throw sjtu::runtime_error();
        }
    }
};

}

#endif