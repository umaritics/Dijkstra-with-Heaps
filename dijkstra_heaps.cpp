#include <bits/stdc++.h>
#include <vector>
#include <queue>
#include <memory>
#include <chrono>
#include <atomic>
#include <thread>
#include <mutex>
#include <random>

using namespace std;
using ll = long long;
using Clock = chrono::high_resolution_clock;
using ns = chrono::nanoseconds;
using us = chrono::microseconds;
using ms = chrono::milliseconds;

/*
 ===============================
 PriorityQueue Interface
 ===============================
*/
class PriorityQueue {
public:
    virtual ~PriorityQueue() = default;
    
    // Core operations
    virtual void insert(int vertex, double key) = 0;
    virtual pair<int, double> extract_min() = 0;
    virtual void decrease_key(int vertex, double new_key) = 0;
    virtual bool empty() const = 0;
    
    // Instrumentation
    virtual void reset_instrumentation() = 0;
    virtual uint64_t get_insert_count() const = 0;
    virtual uint64_t get_extract_count() const = 0;
    virtual uint64_t get_decrease_count() const = 0;
    virtual double get_insert_time_us() const = 0;
    virtual double get_extract_time_us() const = 0;
    virtual double get_decrease_time_us() const = 0;
    
    // Structural properties
    virtual size_t get_heap_height() = 0;
    virtual size_t get_root_count() const = 0;
    virtual size_t get_node_count() const = 0;
    virtual size_t get_memory_bytes() const = 0;
    virtual uint64_t get_cascading_cuts() const = 0; // For Fibonacci heap

    virtual string visualize() const = 0;
    virtual string get_name() const = 0;
};

/*
 ===============================
 Binary Heap Implementation
 ===============================
*/
class BinaryHeap : public PriorityQueue {
private:
    struct Node {
        double key;
        int vertex;
        Node(double k, int v) : key(k), vertex(v) {}
    };
    
    vector<Node> heap_;
    vector<int> positions_; 
    size_t capacity_;
    size_t initial_height_{0};  
    bool height_calculated_{false};
    
    // Instrumentation 
    uint64_t insert_count_{0};
    uint64_t extract_count_{0};
    uint64_t decrease_count_{0};
    double insert_time_us_{0};
    double extract_time_us_{0};
    double decrease_time_us_{0};
    
    // Helper methods
    void swap_nodes(int i, int j) {
        swap(heap_[i], heap_[j]);
        positions_[heap_[i].vertex] = i;
        positions_[heap_[j].vertex] = j;
    }
    
    void sift_up(int idx) {
        while (idx > 0) {
            int parent = (idx - 1) / 2;
            if (heap_[idx].key < heap_[parent].key) {
                swap_nodes(idx, parent);
                idx = parent;
            } else {
                break;
            }
        }
    }
    
    void sift_down(int idx) {
        int size = heap_.size();
        while (true) {
            int left = 2 * idx + 1;
            int right = 2 * idx + 2;
            int smallest = idx;
            
            if (left < size && heap_[left].key < heap_[smallest].key) {
                smallest = left;
            }
            if (right < size && heap_[right].key < heap_[smallest].key) {
                smallest = right;
            }
            
            if (smallest != idx) {
                swap_nodes(idx, smallest);
                idx = smallest;
            } else {
                break;
            }
        }
    }
    
    void ensure_capacity(int vertex) {
        if (vertex >= positions_.size()) {
            size_t new_size = max(positions_.size() * 2, static_cast<size_t>(vertex + 1));
            positions_.resize(new_size, -1);
            capacity_ = new_size;
        }
    }

public:
    BinaryHeap(int max_vertices = 1000000) : capacity_(max_vertices) {
        positions_.resize(max_vertices, -1);
        heap_.reserve(max_vertices);
    }
    
    void insert(int vertex, double key) override {
        auto start = Clock::now();
        
        ensure_capacity(vertex);
        
        if (positions_[vertex] != -1) {
            decrease_key(vertex, key);
            return;
        }
        
        heap_.emplace_back(key, vertex);
        int new_idx = heap_.size() - 1;
        positions_[vertex] = new_idx;
        
        sift_up(new_idx);
        
        auto end = Clock::now();
        insert_count_++;
        insert_time_us_ += chrono::duration_cast<us>(end - start).count();
    }
    
    pair<int, double> extract_min() override {
        auto start = Clock::now();
        
        if (heap_.empty()) {
            auto end = Clock::now();
            extract_time_us_ += chrono::duration_cast<us>(end - start).count();
            return {-1, numeric_limits<double>::infinity()};
        }
        
        Node min_node = heap_[0];
        positions_[min_node.vertex] = -1;
        
        if (heap_.size() > 1) {
            heap_[0] = heap_.back();
            positions_[heap_[0].vertex] = 0;
            heap_.pop_back();
            sift_down(0);
        } else {
            heap_.pop_back();
        }
        
        extract_count_++;
        auto end = Clock::now();
        extract_time_us_ += chrono::duration_cast<us>(end - start).count();
        
        return {min_node.vertex, min_node.key};
    }
    
    void decrease_key(int vertex, double new_key) override {
        auto start = Clock::now();
        
        ensure_capacity(vertex);
        
        if (positions_[vertex] == -1) {
            insert(vertex, new_key);
            return;
        }
        
        int idx = positions_[vertex];
        if (new_key >= heap_[idx].key) {
            auto end = Clock::now();
            decrease_time_us_ += chrono::duration_cast<us>(end - start).count();
            return;
        }
        
        heap_[idx].key = new_key;
        sift_up(idx);
        
        decrease_count_++;
        auto end = Clock::now();
        decrease_time_us_ += chrono::duration_cast<us>(end - start).count();
    }
    
    bool empty() const override {
        return heap_.empty();
    }
    
    void reset_instrumentation() override {
        insert_count_ = extract_count_ = decrease_count_ = 0;
        insert_time_us_ = extract_time_us_ = decrease_time_us_ = 0;
    }
    
    
    string get_name() const override { return "BinaryHeap"; }

    uint64_t get_insert_count() const override { return insert_count_; }
    uint64_t get_extract_count() const override { return extract_count_; }
    uint64_t get_decrease_count() const override { return decrease_count_; }
    double get_insert_time_us() const override { return insert_time_us_; }
    double get_extract_time_us() const override { return extract_time_us_; }
    double get_decrease_time_us() const override { return decrease_time_us_; }
    
    size_t get_heap_height() override {
        if (!height_calculated_ && !heap_.empty()) {
            initial_height_ = static_cast<size_t>(log2(heap_.size())) + 1;
            height_calculated_ = true;
        }
        return initial_height_;
    }
    string visualize() const override {
        stringstream ss;
        ss << "Binary Heap Visualization:\n";
        ss << "Size: " << heap_.size() << " nodes\n";
        //ss << "Height: " << get_heap_height() << "\n";
        return ss.str();
    }
    
    size_t get_root_count() const override { return 1; } 
    size_t get_node_count() const override { return heap_.size(); }
    
    size_t get_memory_bytes() const override {
        return heap_.capacity() * sizeof(Node) + 
               positions_.capacity() * sizeof(int) +
               sizeof(*this);
    }
    
    uint64_t get_cascading_cuts() const override { return 0; } 
};

/*
 ===============================
 Fibonacci Heap Implementation
 ===============================
*/
class FibonacciHeap : public PriorityQueue {
private:
    struct Node {
        double key;
        int vertex;
        int degree;
        bool marked;
        Node* parent;
        Node* child;
        Node* left;
        Node* right;
        
        Node(double k, int v) : key(k), vertex(v), degree(0), marked(false),
                              parent(nullptr), child(nullptr), left(this), right(this) {}
    };
    
    Node* min_node_;
    size_t node_count_;
    
    // Instrumentation
    uint64_t insert_count_{0};
    uint64_t extract_count_{0};
    uint64_t decrease_count_{0};
    double insert_time_us_{0};
    double extract_time_us_{0};
    double decrease_time_us_{0};
    uint64_t cascading_cuts_{0};
    unordered_map<int, Node*> node_map_;
    size_t initial_height_{0};  
    bool height_calculated_{false};
    
    // Helper methods
    void add_to_root_list(Node* node) {
        if (!min_node_) {
            min_node_ = node;
            node->left = node->right = node;
        } else {
            node->right = min_node_;
            node->left = min_node_->left;
            min_node_->left->right = node;
            min_node_->left = node;
            if (node->key < min_node_->key) {
                min_node_ = node;
            }
        }
    }
    
    void remove_from_root_list(Node* node) {
        if (node->right == node) {
            min_node_ = nullptr;
        } else {
            node->left->right = node->right;
            node->right->left = node->left;
            if (node == min_node_) {
                min_node_ = node->right;
            }
        }
    }
    
    void add_to_child_list(Node* parent, Node* node) {
        if (!parent->child) {
            parent->child = node;
            node->left = node->right = node;
        } else {
            node->right = parent->child;
            node->left = parent->child->left;
            parent->child->left->right = node;
            parent->child->left = node;
        }
        node->parent = parent;
        parent->degree++;
    }
    
    void remove_from_child_list(Node* parent, Node* node) {
        if (node->right == node) {
            parent->child = nullptr;
        } else {
            node->left->right = node->right;
            node->right->left = node->left;
            if (parent->child == node) {
                parent->child = node->right;
            }
        }
        node->parent = nullptr;
        parent->degree--;
    }
    
    void consolidate() {
        if (!min_node_) return;
        
        vector<Node*> degree_table(64, nullptr); 
        vector<Node*> roots;
        
        // Collect all roots
        Node* current = min_node_;
        do {
            roots.push_back(current);
            current = current->right;
        } while (current != min_node_);
        
        for (Node* node : roots) {
            Node* x = node;
            int degree = x->degree;
            
            while (degree_table[degree]) {
                Node* y = degree_table[degree];
                if (x->key > y->key) {
                    swap(x, y);
                }
                
                remove_from_root_list(y);
                add_to_child_list(x, y);
                y->marked = false;
                
                degree_table[degree] = nullptr;
                degree++;
            }
            degree_table[degree] = x;
        }
        
        min_node_ = nullptr;
        for (Node* node : degree_table) {
            if (node) {
                add_to_root_list(node);
            }
        }
    }
    
    void cut(Node* node, Node* parent) {
        remove_from_child_list(parent, node);
        add_to_root_list(node);
        node->marked = false;
    }
    
    void cascading_cut(Node* node) {
        Node* parent = node->parent;
        if (parent) {
            if (!node->marked) {
                node->marked = true;
            } else {
                cut(node, parent);
                cascading_cut(parent);
                cascading_cuts_++;
            }
        }
    }
    
    size_t calculate_height(Node* node) const {
        if (!node) return 0;
        
        size_t max_child_height = 0;
        Node* child = node->child;
        
        if (child) {
            Node* current = child;
            do {
                size_t child_height = calculate_height(current);
                max_child_height = max(max_child_height, child_height);
                current = current->right;
            } while (current != child);
        }
        
        return max_child_height + 1;
    }
    
    void consolidate_after_insertions() {
        if (!min_node_ || min_node_->right == min_node_) return;
        
        vector<Node*> degree_table(64, nullptr);
        vector<Node*> roots;
        
        Node* current = min_node_;
        do {
            roots.push_back(current);
            current = current->right;
        } while (current != min_node_);
        
        min_node_ = nullptr;
        
        for (Node* node : roots) {
            node->left = node->right = node;
            add_to_root_list(node);
            
            int degree = node->degree;
            while (degree_table[degree]) {
                Node* other = degree_table[degree];
                if (node->key > other->key) {
                    swap(node, other);
                }
                
                remove_from_root_list(other);
                add_to_child_list(node, other);
                other->marked = false;
                
                degree_table[degree] = nullptr;
                degree++;
            }
            degree_table[degree] = node;
        }
    }

public:
    FibonacciHeap(int max_vertices = 0) : min_node_(nullptr), node_count_(0) {
        (void)max_vertices; 
    }
    
    ~FibonacciHeap() {
        if (min_node_) {
            Node* current = min_node_;
            do {
                Node* next = current->right;
                delete current;
                current = next;
            } while (current != min_node_);
        }
    }
    
    void organize_after_insertions() {
        consolidate_after_insertions();
    }
    
    void insert(int vertex, double key) override {
        auto start = Clock::now();
        
        Node* new_node = new Node(key, vertex);
        add_to_root_list(new_node);
        node_count_++;
        node_map_[vertex] = new_node; 
        
        insert_count_++;
        auto end = Clock::now();
        insert_time_us_ += chrono::duration_cast<us>(end - start).count();
    }
    
    void decrease_key(int vertex, double new_key) override {
        auto start = Clock::now();
        
        auto it = node_map_.find(vertex);
        if (it == node_map_.end()) {
            insert(vertex, new_key);
            return;
        }
        
        Node* node = it->second;
        if (new_key >= node->key) {
            auto end = Clock::now();
            decrease_time_us_ += chrono::duration_cast<us>(end - start).count();
            return;
        }
        
        node->key = new_key;
        Node* parent = node->parent;
        
        if (parent && node->key < parent->key) {
            cut(node, parent);
            cascading_cut(parent);
        }
        
        if (node->key < min_node_->key) {
            min_node_ = node;
        }
        
        decrease_count_++;
        auto end = Clock::now();
        decrease_time_us_ += chrono::duration_cast<us>(end - start).count();
    }
    
    pair<int, double> extract_min() override {
        auto start = Clock::now();
        
        if (!min_node_) {
            auto end = Clock::now();
            extract_time_us_ += chrono::duration_cast<us>(end - start).count();
            return {-1, numeric_limits<double>::infinity()};
        }
        
        Node* min = min_node_;
        int vertex = min->vertex;
        double key = min->key;
        
        node_map_.erase(vertex);
        
        if (min->child) {
            Node* child = min->child;
            do {
                Node* next = child->right;
                add_to_root_list(child);
                child->parent = nullptr;
                child = next;
            } while (child != min->child);
        }
        
        remove_from_root_list(min);
        
        if (min == min->right) {
            min_node_ = nullptr;
        } else {
            min_node_ = min->right;
            consolidate();
        }
        
        delete min;
        node_count_--;
        
        extract_count_++;
        auto end = Clock::now();
        extract_time_us_ += chrono::duration_cast<us>(end - start).count();
        
        return {vertex, key};
    }
    
    bool empty() const override {
        return min_node_ == nullptr;
    }
    
    void reset_instrumentation() override {
        insert_count_ = extract_count_ = decrease_count_ = cascading_cuts_ = 0;
        insert_time_us_ = extract_time_us_ = decrease_time_us_ = 0;
    }
    
    uint64_t get_insert_count() const override { return insert_count_; }
    uint64_t get_extract_count() const override { return extract_count_; }
    uint64_t get_decrease_count() const override { return decrease_count_; }
    double get_insert_time_us() const override { return insert_time_us_; }
    double get_extract_time_us() const override { return extract_time_us_; }
    double get_decrease_time_us() const override { return decrease_time_us_; }
    
    size_t get_heap_height() override {
        if (!min_node_) return 0;
        return calculate_height(min_node_);
    }
     string visualize() const override {
        stringstream ss;
        ss << "Fibonacci Heap Visualization:\n";
        ss << "Nodes: " << node_count_ << "\n";
        ss << "Roots: " << get_root_count() << "\n";
        if (min_node_) {
            ss << "Min key: " << min_node_->key << " (vertex " << min_node_->vertex << ")\n";
        }
        return ss.str();
    }
    
    string get_name() const override { return "FibonacciHeap"; }
    size_t get_root_count() const override {
        if (!min_node_) return 0;
    
        size_t count = 0;
        Node* current = min_node_;
        do {
            count++;
            current = current->right;
        } while (current != min_node_);
        
        return count;
    }
    
    size_t get_node_count() const override { return node_count_; }
    
    size_t get_memory_bytes() const override {
        size_t node_memory = node_count_ * sizeof(Node);
        size_t map_buckets = node_map_.bucket_count() * sizeof(void*);
        size_t map_nodes = node_map_.size() * (sizeof(int) + sizeof(Node*) + sizeof(void*));
        size_t map_overhead = node_map_.size() * 2 * sizeof(void*); 
        
        return node_memory + map_buckets + map_nodes + map_overhead + sizeof(*this);
    }
    
    uint64_t get_cascading_cuts() const override { return cascading_cuts_; }
};

class HollowHeap : public PriorityQueue {
public:
    struct Node {
        int vertex;
        double key;
        Node* child = nullptr;
        Node* next = nullptr;
        Node* sp = nullptr;  // second parent (only for hollow nodes with 2 parents)
        bool hollow = false;
        int rank = 0;
        
        Node(int v, double k) : vertex(v), key(k), hollow(false), rank(0) {}
    };

private:
    Node* root = nullptr;
    unordered_map<int, Node*> nodes;
    vector<Node*> A;  // Array for ranked linking during delete

    // Instrumentation
    uint64_t insert_count_{0};
    uint64_t extract_count_{0};
    uint64_t decrease_count_{0};
    double insert_time_us_{0};
    double extract_time_us_{0};
    double decrease_time_us_{0};
    
    // Helper methods from the paper
    Node* link(Node* v, Node* w) {
        // Unranked link - w becomes child of v (v has smaller key)
        if (!v || !w) return v ? v : w;
        
        if (w->key < v->key) {
            swap(v, w);
        }
        
        // Make w a child of v
        w->next = v->child;
        v->child = w;
        
        return v;
    }
    
    Node* ranked_link(Node* v, Node* w) {
        // Ranked link - only for roots with same rank
        if (!v || !w) return v ? v : w;
        
        if (w->key < v->key) {
            swap(v, w);
        }
        
        // Make w a child of v
        w->next = v->child;
        v->child = w;
        v->rank = v->rank + 1;  // Winner's rank increases
        
        return v;
    }
    
    void add_child(Node* parent, Node* child) {
        child->next = parent->child;
        parent->child = child;
    }
    
    Node* find_min_root(Node* r1, Node* r2) {
        if (!r1) return r2;
        if (!r2) return r1;
        return (r1->key < r2->key) ? r1 : r2;
    }

public:
    HollowHeap(int max_vertices = 1000000) {
        (void)max_vertices; // unused
        // Initialize array for ranked linking (enough for log_phi(max_vertices))
        A.resize(100, nullptr); // Will resize if needed
    }
    
    ~HollowHeap() {
        // Clean up all nodes
        for (auto& pair : nodes) {
            delete pair.second;
        }
        nodes.clear();
        root = nullptr;
    }

    void insert(int vertex, double key) override {
        auto start = Clock::now();
        
        // Create new node with rank 0
        Node* new_node = new Node(vertex, key);
        new_node->rank = 0;
        nodes[vertex] = new_node;
        
        if (!root) {
            root = new_node;
        } else {
            // Unranked link with root
            root = link(root, new_node);
        }
        
        auto end = Clock::now();
        insert_count_++;
        insert_time_us_ += chrono::duration_cast<us>(end - start).count();
    }

    void decrease_key(int vertex, double new_key) override {
        auto start = Clock::now();
        
        Node* u = nodes[vertex];
        if (!u) {
            // Vertex not in heap, insert it
            insert(vertex, new_key);
            return;
        }
        
        if (new_key >= u->key) {
            auto end = Clock::now();
            decrease_time_us_ += chrono::duration_cast<us>(end - start).count();
            return;
        }
        
        if (u == root) {
            // If it's the root, just update key
            u->key = new_key;
        } else {
            // Create new node v
            Node* v = new Node(vertex, new_key);
            
            // Set v's rank = max(0, u->rank - 2) as per paper
            v->rank = max(0, u->rank - 2);
            
            // Update node mapping
            nodes[vertex] = v;
            
            // Mark u as hollow
            u->hollow = true;
            
            // Link v with root (unranked link)
            root = link(root, v);
            
            // If v lost the link (v is not the new root), make u a child of v
            // This gives u a second parent (sp)
            if (root != v) {
                u->sp = v;
                add_child(v, u);
            }
        }
        
        auto end = Clock::now();
        decrease_count_++;
        decrease_time_us_ += chrono::duration_cast<us>(end - start).count();
    }

    pair<int, double> extract_min() override {
    auto start = Clock::now();
    
    if (!root) {
        auto end = Clock::now();
        extract_time_us_ += chrono::duration_cast<us>(end - start).count();
        extract_count_++;
        return {-1, numeric_limits<double>::infinity()};
    }
    
    // Step 1: Find minimum full node in root list
    Node* min_node = nullptr;
    Node* prev_min = nullptr;
    Node* current = root;
    Node* prev = nullptr;
    
    while (current) {
        if (!current->hollow && (!min_node || current->key < min_node->key)) {
            min_node = current;
            prev_min = prev;
        }
        prev = current;
        current = current->next;
    }
    
    // If no full node found (shouldn't happen with proper Dijkstra)
    if (!min_node) {
        auto end = Clock::now();
        extract_time_us_ += chrono::duration_cast<us>(end - start).count();
        extract_count_++;
        return {-1, numeric_limits<double>::infinity()};
    }
    
    // Step 2: Remove min_node from root list
    if (prev_min) {
        prev_min->next = min_node->next;
    } else {
        root = min_node->next;
    }
    
    // Step 3: Add children of min_node to root list
    if (min_node->child) {
        // First, find the last child to connect to root list
        Node* last_child = min_node->child;
        while (last_child->next) {
            last_child = last_child->next;
        }
        
        // Connect child list to root list
        last_child->next = root;
        if (root) {
            // Make children siblings (all at root level)
            Node* child = min_node->child;
            while (child) {
                Node* next_child = child->next;
                child->next = nullptr;  // Reset next pointer
                child = next_child;
            }
            root = min_node->child;
        } else {
            root = min_node->child;
        }
    }
    
    // Step 4: Get return values before deleting
    int vertex = min_node->vertex;
    double key = min_node->key;
    
    // Step 5: Remove from nodes map and delete
    nodes.erase(vertex);
    delete min_node;
    
    // Step 6: Clean up any hollow roots that are now at the front
    while (root && root->hollow) {
        Node* hollow_root = root;
        root = root->next;
        nodes.erase(hollow_root->vertex);
        delete hollow_root;
    }
    
    auto end = Clock::now();
    extract_count_++;
    extract_time_us_ += chrono::duration_cast<us>(end - start).count();
    
    return {vertex, key};
}
    bool empty() const override {
        return root == nullptr;
    }
    
    void reset_instrumentation() override {
        insert_count_ = extract_count_ = decrease_count_ = 0;
        insert_time_us_ = extract_time_us_ = decrease_time_us_ = 0;
    }
    
    uint64_t get_insert_count() const override { return insert_count_; }
    uint64_t get_extract_count() const override { return extract_count_; }
    uint64_t get_decrease_count() const override { return decrease_count_; }
    double get_insert_time_us() const override { return insert_time_us_; }
    double get_extract_time_us() const override { return extract_time_us_; }
    double get_decrease_time_us() const override { return decrease_time_us_; }
    
    size_t get_heap_height() override { 
        return compute_height(root); 
    }
    
    size_t get_root_count() const override { 
        if (!root) return 0;
        size_t count = 0;
        Node* current = root;
        while (current) {
            if (!current->hollow) count++;
            current = current->next;
        }
        return count;
    }
    string visualize() const override {
        stringstream ss;
        ss << "Hollow Heap Visualization:\n";
        ss << "Total nodes: " << nodes.size() << "\n";
        ss << "Roots: " << get_root_count() << "\n";
        if (root) {
            ss << "Root key: " << root->key << " (vertex " << root->vertex << ")\n";
        }
        return ss.str();
    }
    
    string get_name() const override { return "HollowHeap"; }
    
    size_t get_node_count() const override { 
        size_t count = 0;
        for (const auto& pair : nodes) {
            if (!pair.second->hollow) count++;
        }
        return count;
    }
    
    size_t get_memory_bytes() const override { 
        size_t node_size = sizeof(Node);
        size_t nodes_memory = nodes.size() * node_size;
        size_t map_memory = nodes.bucket_count() * sizeof(void*);
        return nodes_memory + map_memory + sizeof(*this);
    }
    
    uint64_t get_cascading_cuts() const override { return 0; } 

private:
    size_t compute_height(Node* n) const {
        if (!n) return 0;
        size_t max_height = 0;
        Node* child = n->child;
        while (child) {
            size_t child_height = compute_height(child);
            if (child_height > max_height) {
                max_height = child_height;
            }
            child = child->next;
        }
        return max_height + 1;
    }
};
/*
 ===============================
 Graph and Algorithm Implementation
 ===============================
*/
struct Edge {
    int to;
    double weight;
    Edge(int t, double w) : to(t), weight(w) {}
};

using Graph = vector<vector<Edge>>;

class GraphLoader {
public:
    static bool load_graph(const string& filename, Graph& graph, int& max_vertex, size_t& edge_count) {
        ifstream file(filename);
        if (!file.is_open()) {
            cerr << "Error: Cannot open file " << filename << endl;
            return false;
        }
        
        graph.clear();
        max_vertex = -1;
        edge_count = 0;
        string line;
        
        while (getline(file, line)) {
            if (line.empty() || line[0] == '#') continue;
            
            stringstream ss(line);
            int u, v;
            double w;
            
            if (ss >> u >> v >> w) {
                max_vertex = max(max_vertex, max(u, v));
                if (graph.size() <= max_vertex) {
                    graph.resize(max_vertex + 1);
                }
                graph[u].emplace_back(v, w);
                edge_count++;
            }
        }
        
        file.close();
        return true;
    }
};

class DijkstraAlgorithm {
private:
    static constexpr double INF = numeric_limits<double>::infinity();
    
public:
    struct Result {
        vector<double> distances;
        double execution_time_ms;
        size_t operations_performed;
        size_t heap_height;
        size_t root_count;
        size_t node_count;
        uint64_t insert_count;
        uint64_t extract_count;
        uint64_t decrease_count;
        double insert_time_us;
        double extract_time_us;
        double decrease_time_us;
    };
    
    static Result run_single_source(const Graph& graph, int source, PriorityQueue& pq) {
        auto start_time = Clock::now();
        
        int n = graph.size();
        vector<double> dist(n, INF);
        vector<bool> visited(n, false);
        
        pq.reset_instrumentation();
        
        // Initialize
        dist[source] = 0.0;
        for (int i = 0; i < n; ++i) {
            pq.insert(i, dist[i]);
        }

        if (auto* fib_heap = dynamic_cast<FibonacciHeap*>(&pq)) {
            fib_heap->organize_after_insertions();
        }
        
        size_t heap_height = pq.get_heap_height();
        size_t root_count = pq.get_root_count();
        size_t node_count = pq.get_node_count();

        while (!pq.empty()) {
            auto [u, current_dist] = pq.extract_min();
            
            if (u == -1 || current_dist == INF) break;
            if (visited[u]) continue;
            
            visited[u] = true;
            
            // Relax edges
            for (const Edge& edge : graph[u]) {
                int v = edge.to;
                double new_dist = current_dist + edge.weight;
                
                if (new_dist < dist[v]) {
                    dist[v] = new_dist;
                    pq.decrease_key(v, new_dist);
                }
            }
        }
        
        auto end_time = Clock::now();
        double elapsed_ms = chrono::duration_cast<ms>(end_time - start_time).count();
        
        Result result;
        result.distances = dist;
        result.execution_time_ms = elapsed_ms;
        result.operations_performed = pq.get_insert_count() + pq.get_extract_count() + pq.get_decrease_count();
        result.heap_height = heap_height;
        result.root_count = root_count;
        result.node_count = node_count;
        result.insert_count = pq.get_insert_count();
        result.extract_count = pq.get_extract_count();
        result.decrease_count = pq.get_decrease_count();
        result.insert_time_us = pq.get_insert_time_us();
        result.extract_time_us = pq.get_extract_time_us();
        result.decrease_time_us = pq.get_decrease_time_us();
        
        return result;
    }
};

/*
 ===============================
 All-Pairs Shortest Path Implementation (Sampled)
 ===============================
*/
class SampledAPSP {
private:
    static constexpr double INF = numeric_limits<double>::infinity();
    
public:
    struct APSPResult {
        double total_execution_time_ms;
        double avg_execution_time_per_source_ms;
        size_t total_operations_performed;
        size_t avg_operations_per_source;
        size_t vertices_processed;
        size_t total_vertices;
        size_t total_edges;
        
        // Detailed operation counts
        uint64_t total_insert_count;
        uint64_t total_extract_count;
        uint64_t total_decrease_count;
        
        // Average operation times
        double avg_insert_time_us;
        double avg_extract_time_us;
        double avg_decrease_time_us;
        
        // Heap properties (average)
        size_t avg_heap_height;
        size_t avg_root_count;
        size_t avg_node_count;
    };
    
    static vector<int> select_sources(const Graph& graph, int sample_size = 100) {
        vector<int> sources;
        int n = graph.size();
        
        if (n <= sample_size) {
            // Use all vertices if graph is small
            for (int i = 0; i < n; ++i) {
                sources.push_back(i);
            }
        } else {
            // Select random sample
            random_device rd;
            mt19937 gen(rd());
            uniform_int_distribution<> dis(0, n - 1);
            
            // Use a set to avoid duplicates
            unordered_set<int> selected;
            while (selected.size() < sample_size) {
                int vertex = dis(gen);
                if (selected.find(vertex) == selected.end()) {
                    selected.insert(vertex);
                    sources.push_back(vertex);
                }
            }
        }
        
        return sources;
    }
    
    static APSPResult run_sampled_apsp(const Graph& graph, const string& heap_type, int sample_size = 100) {
        auto total_start_time = Clock::now();
        
        // Select sources to process
        vector<int> sources = select_sources(graph, sample_size);
        int n = graph.size();
        
        cout << "\nRunning Sampled APSP for " << sources.size() << " sources (out of " << n << " vertices)..." << endl;
        
        // Initialize accumulators
        double total_time = 0.0;
        size_t total_ops = 0;
        uint64_t total_inserts = 0;
        uint64_t total_extracts = 0;
        uint64_t total_decreases = 0;
        double total_insert_time = 0.0;
        double total_extract_time = 0.0;
        double total_decrease_time = 0.0;
        size_t total_heap_height = 0;
        size_t total_root_count = 0;
        size_t total_node_count = 0;
        
        int processed = 0;
        for (int source : sources) {
            processed++;
            if (processed % max(1, (int)sources.size() / 10) == 0) {
                cout << "  Processed " << processed << "/" << sources.size() 
                     << " sources (" << (processed * 100 / sources.size()) << "%)" << endl;
            }
            
            // Create a fresh heap for each source
            unique_ptr<PriorityQueue> pq;
            if (heap_type == "binary") {
                pq = make_unique<BinaryHeap>(n);
            } else if (heap_type == "fibonacci") {
                pq = make_unique<FibonacciHeap>(n);
            } else if (heap_type == "hollow") {
                pq = make_unique<HollowHeap>(n);
            } else {
                throw invalid_argument("Unknown heap type: " + heap_type);
            }
            
            // Run Dijkstra from this source
            auto result = DijkstraAlgorithm::run_single_source(graph, source, *pq);
            
            // Accumulate statistics
            total_time += result.execution_time_ms;
            total_ops += result.operations_performed;
            total_inserts += result.insert_count;
            total_extracts += result.extract_count;
            total_decreases += result.decrease_count;
            total_insert_time += result.insert_time_us;
            total_extract_time += result.extract_time_us;
            total_decrease_time += result.decrease_time_us;
            total_heap_height += result.heap_height;
            total_root_count += result.root_count;
            total_node_count += result.node_count;
        }
        
        auto total_end_time = Clock::now();
        double total_elapsed_ms = chrono::duration_cast<ms>(total_end_time - total_start_time).count();
        
        // Calculate averages
        int num_sources = sources.size();
        APSPResult apsp_result;
        apsp_result.total_execution_time_ms = total_elapsed_ms;
        apsp_result.avg_execution_time_per_source_ms = total_time / num_sources;
        apsp_result.total_operations_performed = total_ops;
        apsp_result.avg_operations_per_source = total_ops / num_sources;
        apsp_result.vertices_processed = num_sources;
        apsp_result.total_vertices = n;
        
        size_t edge_count = 0;
        for (const auto& edges : graph) {
            edge_count += edges.size();
        }
        apsp_result.total_edges = edge_count;
        
        apsp_result.total_insert_count = total_inserts;
        apsp_result.total_extract_count = total_extracts;
        apsp_result.total_decrease_count = total_decreases;
        
        apsp_result.avg_insert_time_us = total_inserts > 0 ? total_insert_time / total_inserts : 0.0;
        apsp_result.avg_extract_time_us = total_extracts > 0 ? total_extract_time / total_extracts : 0.0;
        apsp_result.avg_decrease_time_us = total_decreases > 0 ? total_decrease_time / total_decreases : 0.0;
        
        apsp_result.avg_heap_height = total_heap_height / num_sources;
        apsp_result.avg_root_count = total_root_count / num_sources;
        apsp_result.avg_node_count = total_node_count / num_sources;
        
        return apsp_result;
    }
};

/*
 ===============================
 Experiment and Reporting
 ===============================
*/
struct ExperimentMetrics {
    string heap_name;
    size_t graph_nodes;
    size_t graph_edges;
    size_t sources_processed;
    
    // Operation counts
    uint64_t total_insert_count;
    uint64_t total_extract_count;
    uint64_t total_decrease_count;
    
    // Average times per operation (microseconds)
    double avg_insert_time_us;
    double avg_extract_time_us;
    double avg_decrease_time_us;
    
    // Performance
    double total_runtime_ms;
    double avg_dijkstra_time_ms;
    
    // Heap properties
    size_t avg_heap_height;
    size_t avg_root_count;
    size_t avg_node_count;
    
    // Memory usage
    double memory_usage_mb;
    
    // For Fibonacci heap
    uint64_t cascading_cuts;
};

class APSPExperimentRunner {
public:
    static ExperimentMetrics run_apsp_experiment(const Graph& graph, const string& heap_type, int sample_size = 100) {
        cout << "\nRunning Sampled APSP with " << heap_type << " heap..." << endl;
        
        // Run sampled APSP
        auto result = SampledAPSP::run_sampled_apsp(graph, heap_type, sample_size);
        
        // Create a sample heap to get memory usage
        unique_ptr<PriorityQueue> sample_heap;
        if (heap_type == "binary") {
            sample_heap = make_unique<BinaryHeap>(graph.size());
        } else if (heap_type == "fibonacci") {
            sample_heap = make_unique<FibonacciHeap>(graph.size());
        } else if (heap_type == "hollow") {
            sample_heap = make_unique<HollowHeap>(graph.size());
        }
        
        // Initialize the heap to get memory usage
        vector<double> dist(graph.size(), numeric_limits<double>::infinity());
        dist[0] = 0.0;
        for (int i = 0; i < min(1000, (int)graph.size()); ++i) {
            sample_heap->insert(i, dist[i]);
        }
        
        ExperimentMetrics metrics;
        metrics.heap_name = heap_type;
        metrics.graph_nodes = result.total_vertices;
        metrics.graph_edges = result.total_edges;
        metrics.sources_processed = result.vertices_processed;
        
        // Operation counts from actual runs
        metrics.total_insert_count = result.total_insert_count;
        metrics.total_extract_count = result.total_extract_count;
        metrics.total_decrease_count = result.total_decrease_count;
        
        // Average times
        metrics.avg_insert_time_us = result.avg_insert_time_us;
        metrics.avg_extract_time_us = result.avg_extract_time_us;
        metrics.avg_decrease_time_us = result.avg_decrease_time_us;
        
        // Performance metrics
        metrics.total_runtime_ms = result.total_execution_time_ms;
        metrics.avg_dijkstra_time_ms = result.avg_execution_time_per_source_ms;
        
        // Heap properties
        metrics.avg_heap_height = result.avg_heap_height;
        metrics.avg_root_count = result.avg_root_count;
        metrics.avg_node_count = result.avg_node_count;
        
        // Memory usage
        metrics.memory_usage_mb = sample_heap->get_memory_bytes() / (1024.0 * 1024.0);
        metrics.cascading_cuts = sample_heap->get_cascading_cuts();
        
        return metrics;
    }
    
    static void print_metrics(const vector<ExperimentMetrics>& metrics_list) {
        cout << "\n" << string(180, '=') << "\n";
        cout << "SAMPLED ALL-PAIRS SHORTEST PATH EXPERIMENT RESULTS\n";
        cout << string(180, '=') << "\n";
        
        printf("%-12s %-8s %-8s %-8s %-10s %-10s %-10s %-10s %-10s %-10s %-10s %-8s %-8s %-8s\n",
               "Heap", "Nodes", "Edges", "Sources", "Ins(μs)", "Ext(μs)", "Dec(μs)",
               "Total(s)", "Avg/ms", "Height", "Roots", "Nodes", "Mem(MB)", "Cascades");
        cout << string(180, '-') << "\n";
        
        for (const auto& m : metrics_list) {
            printf("%-12s %-8zu %-8zu %-8zu %-10.3f %-10.3f %-10.3f %-10.2f %-10.2f %-10zu %-10zu %-8zu %-8.1f %-8llu\n",
                   m.heap_name.c_str(), m.graph_nodes, m.graph_edges, m.sources_processed,
                   m.avg_insert_time_us, m.avg_extract_time_us, m.avg_decrease_time_us,
                   m.total_runtime_ms / 1000.0, m.avg_dijkstra_time_ms,
                   m.avg_heap_height, m.avg_root_count, m.avg_node_count,
                   m.memory_usage_mb, m.cascading_cuts);
        }
        
        cout << "\nNote: Results are based on sampled vertices (not full APSP for large graphs)\n";
    }
    
    static void save_to_file(const vector<ExperimentMetrics>& metrics_list, const string& filename) {
        ofstream file(filename);
        if (!file.is_open()) {
            cerr << "Error: Cannot open file " << filename << " for writing" << endl;
            return;
        }
        
        file << "Heap,Nodes,Edges,Sources_Processed,"
             << "Total_Inserts,Total_Extracts,Total_Decreases,"
             << "Avg_Insert_us,Avg_Extract_us,Avg_Decrease_us,"
             << "Total_runtime_s,Avg_per_source_ms,"
             << "Avg_Heap_Height,Avg_Root_Count,Avg_Node_Count,"
             << "Memory_MB,Cascading_cuts\n";
             
        for (const auto& m : metrics_list) {
            file << m.heap_name << "," << m.graph_nodes << "," << m.graph_edges << "," << m.sources_processed << ","
                 << m.total_insert_count << "," << m.total_extract_count << "," << m.total_decrease_count << ","
                 << m.avg_insert_time_us << "," << m.avg_extract_time_us << "," << m.avg_decrease_time_us << ","
                 << m.total_runtime_ms / 1000.0 << "," << m.avg_dijkstra_time_ms << ","
                 << m.avg_heap_height << "," << m.avg_root_count << "," << m.avg_node_count << ","
                 << m.memory_usage_mb << "," << m.cascading_cuts << "\n";
        }
        
        file.close();
        cout << "\nAPSP results saved to " << filename << endl;
    }
};

/*
 ===============================
 Experiment B - Operation Profiling
 ===============================
*/
class OperationProfiler {
public:
    enum OperationType { INSERT, EXTRACT_MIN, DECREASE_KEY };
    
    struct Operation {
        OperationType type;
        int vertex;
        double key;
        
        Operation(OperationType t, int v, double k) : type(t), vertex(v), key(k) {}
    };
    
    struct ProfileResult {
        string heap_name;
        double total_time_ms;
        double avg_insert_time_us;
        double avg_extract_time_us;
        double avg_decrease_time_us;
        uint64_t insert_count;
        uint64_t extract_count;
        uint64_t decrease_count;
    };
    
    static vector<Operation> generate_operations(int count, int max_vertices) {
        vector<Operation> operations;
        operations.reserve(count);
        
        random_device rd;
        mt19937 gen(rd());
        uniform_int_distribution<> type_dist(0, 2);
        uniform_int_distribution<> vertex_dist(0, max_vertices - 1);
        uniform_real_distribution<double> key_dist(0.0, 1000.0);
        
        vector<bool> in_heap(max_vertices, false);
        vector<int> current_vertices;
        
        for (int i = 0; i < count; ++i) {
            OperationType type = static_cast<OperationType>(type_dist(gen));
            int vertex = vertex_dist(gen);
            double key = key_dist(gen);
            
            if (type == DECREASE_KEY && !in_heap[vertex] && !current_vertices.empty()) {
                uniform_int_distribution<> idx_dist(0, current_vertices.size() - 1);
                vertex = current_vertices[idx_dist(gen)];
            }
            
            operations.emplace_back(type, vertex, key);
            
            if (type == INSERT && !in_heap[vertex]) {
                in_heap[vertex] = true;
                current_vertices.push_back(vertex);
            } else if (type == EXTRACT_MIN && !current_vertices.empty()) {
                int extracted_vertex = current_vertices.back();
                current_vertices.pop_back();
                in_heap[extracted_vertex] = false;
            }
        }
        
        return operations;
    }
    
    static ProfileResult profile_operations(const vector<Operation>& operations, 
                                          const string& heap_type, 
                                          int max_vertices) {
        unique_ptr<PriorityQueue> pq;
        
        if (heap_type == "binary") {
            pq = make_unique<BinaryHeap>(max_vertices);
        } else if (heap_type == "fibonacci") {
            pq = make_unique<FibonacciHeap>(max_vertices);
        } else if (heap_type == "hollow") {
            pq = make_unique<HollowHeap>(max_vertices);
        } else {
            throw invalid_argument("Unknown heap type: " + heap_type);
        }
        
        pq->reset_instrumentation();
        auto start_time = Clock::now();
        
        for (const auto& op : operations) {
            switch (op.type) {
                case INSERT:
                    pq->insert(op.vertex, op.key);
                    break;
                case EXTRACT_MIN:
                    pq->extract_min();
                    break;
                case DECREASE_KEY:
                    pq->decrease_key(op.vertex, op.key);
                    break;
            }
        }
        
        auto end_time = Clock::now();
        double total_time_ms = chrono::duration_cast<ms>(end_time - start_time).count();
        
        ProfileResult result;
        result.heap_name = heap_type;
        result.total_time_ms = total_time_ms;
        result.insert_count = pq->get_insert_count();
        result.extract_count = pq->get_extract_count();
        result.decrease_count = pq->get_decrease_count();
        
        result.avg_insert_time_us = result.insert_count > 0 ? 
            pq->get_insert_time_us() / result.insert_count : 0.0;
        result.avg_extract_time_us = result.extract_count > 0 ? 
            pq->get_extract_time_us() / result.extract_count : 0.0;
        result.avg_decrease_time_us = result.decrease_count > 0 ? 
            pq->get_decrease_time_us() / result.decrease_count : 0.0;
        
        return result;
    }
    
    static void run_operation_profiling_experiment() {
        cout << "\n" << string(80, '=') << "\n";
        cout << "EXPERIMENT B - OPERATION PROFILING\n";
        cout << "Generating 100,000 random operations...\n";
        cout << string(80, '=') << "\n";
        
        const int NUM_OPERATIONS = 100000;
        const int MAX_VERTICES = 10000;
        
        auto operations = generate_operations(NUM_OPERATIONS, MAX_VERTICES);
        
        vector<string> heap_types = {"binary", "fibonacci", "hollow"};
        vector<ProfileResult> results;
        
        for (const auto& heap_type : heap_types) {
            cout << "Profiling " << heap_type << " heap..." << endl;
            try {
                auto result = profile_operations(operations, heap_type, MAX_VERTICES);
                results.push_back(result);
                cout << "  Completed in " << result.total_time_ms << " ms" << endl;
            } catch (const exception& e) {
                cerr << "  Error profiling " << heap_type << " heap: " << e.what() << endl;
            }
        }
        
        print_profiling_results(results);
        save_profiling_results(results, "operation_profiling_results.csv");
    }
    
    static void print_profiling_results(const vector<ProfileResult>& results) {
        cout << "\n" << string(120, '=') << "\n";
        cout << "OPERATION PROFILING RESULTS (100,000 operations)\n";
        cout << string(120, '=') << "\n";
        
        printf("%-12s %-12s %-12s %-12s %-12s %-12s %-12s %-12s\n",
               "Heap", "Total(ms)", "Ins_avg(μs)", "Ext_avg(μs)", "Dec_avg(μs)",
               "Ins_count", "Ext_count", "Dec_count");
        cout << string(120, '-') << "\n";
        
        for (const auto& r : results) {
            printf("%-12s %-12.2f %-12.3f %-12.3f %-12.3f %-12llu %-12llu %-12llu\n",
                   r.heap_name.c_str(), r.total_time_ms,
                   r.avg_insert_time_us, r.avg_extract_time_us, r.avg_decrease_time_us,
                   r.insert_count, r.extract_count, r.decrease_count);
        }
    }
    
    static void save_profiling_results(const vector<ProfileResult>& results, const string& filename) {
        ofstream file(filename);
        if (!file.is_open()) {
            cerr << "Error: Cannot open file " << filename << " for writing" << endl;
            return;
        }
        
        file << "Heap,Total_ms,Insert_avg_us,Extract_avg_us,Decrease_avg_us,"
             << "Insert_count,Extract_count,Decrease_count\n";
             
        for (const auto& r : results) {
            file << r.heap_name << "," << r.total_time_ms << ","
                 << r.avg_insert_time_us << "," << r.avg_extract_time_us << "," << r.avg_decrease_time_us << ","
                 << r.insert_count << "," << r.extract_count << "," << r.decrease_count << "\n";
        }
        
        file.close();
        cout << "Profiling results saved to " << filename << endl;
    }
};
/*
 ===============================
 Heap Evolution Visualizer - FIXED VERSION
 ===============================
*/
class HeapEvolutionVisualizer {
private:
    struct HeapSnapshot {
        int step;
        size_t heap_height;
        size_t root_count;
        size_t node_count;
        int current_vertex;
        double current_distance;
        string operation; // "insert", "extract", "decrease"
    };
    
    // Custom heap wrapper to track evolution
    class TrackableHeap : public PriorityQueue {
    private:
        unique_ptr<PriorityQueue> heap;
        vector<HeapSnapshot>& snapshots;
        int& step_counter;
        string heap_name;
        
    public:
        TrackableHeap(unique_ptr<PriorityQueue> h, vector<HeapSnapshot>& snaps, 
                     int& step, const string& name)
            : heap(move(h)), snapshots(snaps), step_counter(step), heap_name(name) {}
        
        void insert(int vertex, double key) override {
            heap->insert(vertex, key);
            take_snapshot("insert", vertex, key);
        }
        
        pair<int, double> extract_min() override {
            auto result = heap->extract_min();
            if (result.first != -1) {
                take_snapshot("extract_min", result.first, result.second);
            }
            return result;
        }
        
        void decrease_key(int vertex, double new_key) override {
            heap->decrease_key(vertex, new_key);
            take_snapshot("decrease_key", vertex, new_key);
        }
        
        bool empty() const override {
            return heap->empty();
        }
        
        void reset_instrumentation() override {
            heap->reset_instrumentation();
        }
        
        uint64_t get_insert_count() const override { return heap->get_insert_count(); }
        uint64_t get_extract_count() const override { return heap->get_extract_count(); }
        uint64_t get_decrease_count() const override { return heap->get_decrease_count(); }
        double get_insert_time_us() const override { return heap->get_insert_time_us(); }
        double get_extract_time_us() const override { return heap->get_extract_time_us(); }
        double get_decrease_time_us() const override { return heap->get_decrease_time_us(); }
        
        size_t get_heap_height() override { return heap->get_heap_height(); }
        size_t get_root_count() const override { return heap->get_root_count(); }
        size_t get_node_count() const override { return heap->get_node_count(); }
        size_t get_memory_bytes() const override { return heap->get_memory_bytes(); }
        uint64_t get_cascading_cuts() const override { return heap->get_cascading_cuts(); }
        
        string visualize() const override { return heap->visualize(); }
        string get_name() const override { return heap_name; }
        
    private:
        void take_snapshot(const string& op, int vertex, double key_or_dist) {
            HeapSnapshot snap;
            snap.step = step_counter++;
            snap.heap_height = get_heap_height();
            snap.root_count = get_root_count();
            snap.node_count = get_node_count();
            snap.current_vertex = vertex;
            snap.current_distance = key_or_dist;
            snap.operation = op;
            snapshots.push_back(snap);
        }
    };
    
public:
    static void compare_heap_evolutions(const Graph& graph, int source, 
                                       const vector<string>& heap_types) {
        cout << "\n" << string(80, '=') << "\n";
        cout << "COMPARATIVE HEAP EVOLUTION VISUALIZATION\n";
        cout << "Source: " << source << ", Graph size: " << graph.size() << " vertices\n";
        cout << string(80, '=') << "\n\n";
        
        vector<vector<HeapSnapshot>> all_snapshots;
        
        // Collect data for each heap type
        for (const auto& heap_type : heap_types) {
            cout << "\n" << string(60, '-') << "\n";
            cout << "Running Dijkstra with " << heap_type << " heap...\n";
            cout << string(60, '-') << "\n";
            
            vector<HeapSnapshot> snapshots = collect_heap_snapshots(graph, source, heap_type);
            all_snapshots.push_back(snapshots);
            
            // Show summary
            show_heap_summary(snapshots, heap_type);
        }
        
        // Generate comparative visualization
        generate_comparative_charts(all_snapshots, heap_types, source);
    }
    
    static void visualize_single_heap(const Graph& graph, int source, 
                                     const string& heap_type, bool show_details) {
        cout << "\n" << string(80, '=') << "\n";
        cout << "HEAP EVOLUTION: " << heap_type << " Heap\n";
        cout << "Source: " << source << ", Graph size: " << graph.size() << " vertices\n";
        cout << string(80, '=') << "\n\n";
        
        vector<HeapSnapshot> snapshots = collect_heap_snapshots(graph, source, heap_type);
        
        // Display evolution
        display_evolution(snapshots, heap_type, show_details);
        
        // Generate charts
        generate_single_heap_charts(snapshots, heap_type, source);
    }

private:
    static vector<HeapSnapshot> collect_heap_snapshots(const Graph& graph, int source, 
                                                      const string& heap_type) {
        vector<HeapSnapshot> snapshots;
        int step_counter = 0;
        
        // Create trackable heap
        unique_ptr<PriorityQueue> base_heap;
        if (heap_type == "binary") {
            base_heap = make_unique<BinaryHeap>(graph.size());
        } else if (heap_type == "fibonacci") {
            base_heap = make_unique<FibonacciHeap>(graph.size());
        } else if (heap_type == "hollow") {
            base_heap = make_unique<HollowHeap>(graph.size());
        }
        
        TrackableHeap heap(move(base_heap), snapshots, step_counter, heap_type);
        
        vector<double> dist(graph.size(), numeric_limits<double>::infinity());
        vector<bool> visited(graph.size(), false);
        dist[source] = 0.0;
        
        // Take initial snapshot
        HeapSnapshot init_snap;
        init_snap.step = step_counter++;
        init_snap.heap_height = heap.get_heap_height();
        init_snap.root_count = heap.get_root_count();
        init_snap.node_count = heap.get_node_count();
        init_snap.operation = "start";
        init_snap.current_vertex = -1;
        init_snap.current_distance = 0;
        snapshots.push_back(init_snap);
        
        // Insert all vertices
        int insert_count = 0;
        for (int i = 0; i < graph.size(); i++) {
            heap.insert(i, dist[i]);
            insert_count++;
            
            // Take occasional snapshots during insertion for large graphs
            if (graph.size() > 1000 && insert_count % (graph.size() / 20) == 0) {
                cout << "  Inserted " << insert_count << "/" << graph.size() 
                     << " vertices...\n";
            }
        }
        
        cout << "  All " << graph.size() << " vertices inserted.\n";
        
        // Dijkstra main loop
        int extract_count = 0;
        int total_relaxations = 0;
        while (!heap.empty()) {
            auto [u, current_dist] = heap.extract_min();
            
            if (u == -1) break;
            if (visited[u]) continue;
            
            visited[u] = true;
            extract_count++;
            
            // Show progress for large graphs
            if (graph.size() > 1000 && extract_count % 100 == 0) {
                cout << "  Processed " << extract_count << " vertices...\n";
            }
            
            // Relax edges
            for (const Edge& edge : graph[u]) {
                int v = edge.to;
                double new_dist = current_dist + edge.weight;
                
                if (new_dist < dist[v]) {
                    dist[v] = new_dist;
                    heap.decrease_key(v, new_dist);
                    total_relaxations++;
                }
            }
        }
        
        // Take final snapshot
        HeapSnapshot final_snap;
        final_snap.step = step_counter++;
        final_snap.heap_height = heap.get_heap_height();
        final_snap.root_count = heap.get_root_count();
        final_snap.node_count = heap.get_node_count();
        final_snap.operation = "end";
        final_snap.current_vertex = -1;
        final_snap.current_distance = 0;
        snapshots.push_back(final_snap);
        
        cout << "  Dijkstra completed. Extracted " << extract_count 
             << " vertices, " << total_relaxations << " relaxations.\n";
        
        return snapshots;
    }
    
    static void show_heap_summary(const vector<HeapSnapshot>& snapshots, 
                                 const string& heap_type) {
        if (snapshots.size() < 2) {
            cout << "  No evolution data collected.\n";
            return;
        }
        
        // Find key statistics
        size_t max_height = 0, max_roots = 0, max_nodes = 0;
        double avg_height = 0, avg_roots = 0, avg_nodes = 0;
        
        // Skip first and last snapshots (start and end)
        int count = 0;
        for (size_t i = 1; i < snapshots.size() - 1; i++) {
            const auto& snap = snapshots[i];
            max_height = max(max_height, snap.heap_height);
            max_roots = max(max_roots, snap.root_count);
            max_nodes = max(max_nodes, snap.node_count);
            avg_height += snap.heap_height;
            avg_roots += snap.root_count;
            avg_nodes += snap.node_count;
            count++;
        }
        
        if (count > 0) {
            avg_height /= count;
            avg_roots /= count;
            avg_nodes /= count;
        }
        
        const auto& last = snapshots[snapshots.size() - 2]; // Last meaningful snapshot
        
        printf("  Max Height: %zu, Max Roots: %zu, Max Nodes: %zu\n",
               max_height, max_roots, max_nodes);
        printf("  Avg Height: %.2f, Avg Roots: %.2f, Avg Nodes: %.2f\n",
               avg_height, avg_roots, avg_nodes);
        printf("  Final (before end): Height=%zu, Roots=%zu, Nodes=%zu\n",
               last.heap_height, last.root_count, last.node_count);
    }
    
    static void display_evolution(const vector<HeapSnapshot>& snapshots,
                                 const string& heap_type, bool show_details) {
        if (snapshots.empty()) return;
        
        cout << "\nEvolution Summary for " << heap_type << " heap:\n";
        cout << string(60, '-') << "\n";
        
        // Show key snapshots
        int show_count = min((int)snapshots.size(), show_details ? 50 : 10);
        int step_interval = max(1, (int)snapshots.size() / show_count);
        
        printf("%-6s %-12s %-8s %-8s %-8s %-12s\n",
               "Step", "Operation", "Height", "Roots", "Nodes", "Vertex(Dist)");
        cout << string(60, '-') << "\n";
        
        for (int i = 0; i < snapshots.size(); i += step_interval) {
            const auto& snap = snapshots[i];
            string vertex_info = snap.current_vertex == -1 ? "-" : 
                to_string(snap.current_vertex) + "(" + 
                (snap.current_distance == numeric_limits<double>::infinity() ? 
                 "INF" : to_string(snap.current_distance)) + ")";
            
            printf("%-6d %-12s %-8zu %-8zu %-8zu %-12s\n",
                   snap.step, snap.operation.c_str(),
                   snap.heap_height, snap.root_count, snap.node_count,
                   vertex_info.c_str());
        }
        
        // Show statistics
        if (snapshots.size() > 2) {
            cout << string(60, '-') << "\n";
            
            // Count operations
            int inserts = 0, extracts = 0, decreases = 0;
            for (const auto& snap : snapshots) {
                if (snap.operation == "insert") inserts++;
                else if (snap.operation == "extract_min") extracts++;
                else if (snap.operation == "decrease_key") decreases++;
            }
            
            printf("Total: %zu snapshots | Inserts: %d | Extracts: %d | Decreases: %d\n",
                   snapshots.size(), inserts, extracts, decreases);
        }
    }
    
    static void generate_single_heap_charts(const vector<HeapSnapshot>& snapshots,
                                           const string& heap_type, int source) {
        // Generate CSV file
        string filename = "heap_evolution_" + heap_type + "_source" + to_string(source) + ".csv";
        ofstream csv_file(filename);
        
        if (!csv_file.is_open()) {
            cerr << "Error creating CSV file: " << filename << endl;
            return;
        }
        
        csv_file << "step,operation,heap_height,root_count,node_count,current_vertex,current_distance\n";
        
        for (const auto& snap : snapshots) {
            csv_file << snap.step << ","
                     << snap.operation << ","
                     << snap.heap_height << ","
                     << snap.root_count << ","
                     << snap.node_count << ","
                     << snap.current_vertex << ","
                     << snap.current_distance << "\n";
        }
        
        csv_file.close();
        cout << "\nEvolution data saved to: " << filename << "\n";
    }
    
    static void generate_comparative_charts(const vector<vector<HeapSnapshot>>& all_snapshots,
                                           const vector<string>& heap_types, int source) {
        // Generate comparative CSV
        string filename = "heap_comparison_source" + to_string(source) + ".csv";
        ofstream csv_file(filename);
        
        if (!csv_file.is_open()) {
            cerr << "Error creating CSV file: " << filename << endl;
            return;
        }
        
        csv_file << "heap_type,step,heap_height,root_count,node_count\n";
        
        // Normalize steps for comparison
        for (size_t i = 0; i < all_snapshots.size(); i++) {
            if (all_snapshots[i].empty()) continue;
            
            // Resample to 100 points for comparison
            int sample_rate = max(1, (int)all_snapshots[i].size() / 100);
            
            for (size_t j = 0; j < all_snapshots[i].size(); j += sample_rate) {
                const auto& snap = all_snapshots[i][j];
                csv_file << heap_types[i] << ","
                         << j << ","
                         << snap.heap_height << ","
                         << snap.root_count << ","
                         << snap.node_count << "\n";
            }
        }
        
        csv_file.close();
        
        // Show comparative statistics
        cout << "\n" << string(80, '-') << "\n";
        cout << "COMPARATIVE ANALYSIS\n";
        cout << string(80, '-') << "\n\n";
        
        cout << "Peak Heap Properties:\n";
        cout << string(70, '-') << "\n";
        printf("%-12s %-12s %-12s %-12s %-12s\n", 
               "Heap", "Max Height", "Max Roots", "Max Nodes", "Snapshots");
        cout << string(70, '-') << "\n";
        
        for (size_t i = 0; i < all_snapshots.size(); i++) {
            if (all_snapshots[i].size() > 2) {
                size_t max_height = 0, max_roots = 0, max_nodes = 0;
                
                // Skip first and last (start/end)
                for (size_t j = 1; j < all_snapshots[i].size() - 1; j++) {
                    const auto& snap = all_snapshots[i][j];
                    max_height = max(max_height, snap.heap_height);
                    max_roots = max(max_roots, snap.root_count);
                    max_nodes = max(max_nodes, snap.node_count);
                }
                
                printf("%-12s %-12zu %-12zu %-12zu %-12zu\n",
                       heap_types[i].c_str(),
                       max_height,
                       max_roots,
                       max_nodes,
                       all_snapshots[i].size());
            }
        }
        
        cout << "\nComparative data saved to: " << filename << "\n";
        
        // Generate plotting script
        generate_plotting_script(heap_types, source, all_snapshots);
    }
    
    static void generate_plotting_script(const vector<string>& heap_types, int source,
                                        const vector<vector<HeapSnapshot>>& all_snapshots) {
        string filename = "plot_heap_evolution.py";
        ofstream py_file(filename);
        
        if (!py_file.is_open()) return;
        
        py_file << "import pandas as pd\n";
        py_file << "import matplotlib.pyplot as plt\n";
        py_file << "import numpy as np\n";
        py_file << "import seaborn as sns\n\n";
        
        py_file << "# Set style\n";
        py_file << "sns.set_style('whitegrid')\n";
        py_file << "plt.figure(figsize=(15, 10))\n\n";
        
        py_file << "# Colors for different heap types\n";
        py_file << "colors = {'binary': 'blue', 'fibonacci': 'green', 'hollow': 'red'}\n\n";
        
        // Generate plots for each heap type
        for (size_t i = 0; i < heap_types.size(); i++) {
            string csv_file = "heap_evolution_" + heap_types[i] + "_source" + to_string(source) + ".csv";
            py_file << "# Load " << heap_types[i] << " heap data\n";
            py_file << "df_" << heap_types[i] << " = pd.read_csv('" << csv_file << "')\n";
            py_file << "print('" << heap_types[i] << " heap: ' + str(len(df_" << heap_types[i] << ")) + ' snapshots')\n\n";
        }
        
        py_file << "# Plot 1: Heap Height Evolution\n";
        py_file << "plt.subplot(3, 1, 1)\n";
        for (size_t i = 0; i < heap_types.size(); i++) {
            py_file << "plt.plot(df_" << heap_types[i] << "['step'], df_" << heap_types[i] 
                    << "['heap_height'], label='" << heap_types[i] 
                    << "', color=colors['" << heap_types[i] << "'], linewidth=2, alpha=0.8)\n";
        }
        py_file << "plt.title('Heap Height Evolution During Dijkstra (Source: " << source << ")', fontsize=14)\n";
        py_file << "plt.ylabel('Heap Height', fontsize=12)\n";
        py_file << "plt.legend(fontsize=10)\n";
        py_file << "plt.grid(True, alpha=0.3)\n\n";
        
        py_file << "# Plot 2: Number of Roots Evolution\n";
        py_file << "plt.subplot(3, 1, 2)\n";
        for (size_t i = 0; i < heap_types.size(); i++) {
            py_file << "plt.plot(df_" << heap_types[i] << "['step'], df_" << heap_types[i] 
                    << "['root_count'], label='" << heap_types[i] 
                    << "', color=colors['" << heap_types[i] << "'], linewidth=2, alpha=0.8)\n";
        }
        py_file << "plt.title('Number of Roots Evolution', fontsize=14)\n";
        py_file << "plt.ylabel('Number of Roots', fontsize=12)\n";
        py_file << "plt.legend(fontsize=10)\n";
        py_file << "plt.grid(True, alpha=0.3)\n\n";
        
        py_file << "# Plot 3: Node Count Evolution\n";
        py_file << "plt.subplot(3, 1, 3)\n";
        for (size_t i = 0; i < heap_types.size(); i++) {
            py_file << "plt.plot(df_" << heap_types[i] << "['step'], df_" << heap_types[i] 
                    << "['node_count'], label='" << heap_types[i] 
                    << "', color=colors['" << heap_types[i] << "'], linewidth=2, alpha=0.8)\n";
        }
        py_file << "plt.title('Node Count Evolution', fontsize=14)\n";
        py_file << "plt.xlabel('Algorithm Step', fontsize=12)\n";
        py_file << "plt.ylabel('Node Count', fontsize=12)\n";
        py_file << "plt.legend(fontsize=10)\n";
        py_file << "plt.grid(True, alpha=0.3)\n\n";
        
        py_file << "# Save figure\n";
        py_file << "plt.tight_layout()\n";
        py_file << "plt.savefig('heap_evolution_comparison_source" << source << ".png', \n";
        py_file << "            dpi=300, bbox_inches='tight', facecolor='white')\n";
        py_file << "plt.show()\n\n";
        py_file << "print('\\nPlot saved as: heap_evolution_comparison_source" << source << ".png')\n";
        py_file << "print('Note: The plots show heap evolution during Dijkstra execution.')\n";
        py_file << "print('Key observations:')\n";
        py_file << "print('1. Binary heap maintains height O(log n) throughout')\n";
        py_file << "print('2. Fibonacci heap may have multiple roots during execution')\n";
        py_file << "print('3. Hollow heap may show different patterns due to lazy deletion')\n";
        
        py_file.close();
        
        cout << "\nPython plotting script generated: " << filename << "\n";
        cout << "Run: python " << filename << " to generate comparative plots.\n";
    }
};void run_heap_evolution_experiment(const Graph& graph, int sample_size) {
    cout << "\n" << string(80, '=') << "\n";
    cout << "HEAP EVOLUTION VISUALIZATION EXPERIMENT\n";
    cout << string(80, '=') << "\n\n";
    
    // Select source vertices
    vector<int> sources;
    if (sample_size == 1) {
        sources.push_back(0);
    } else {
        // Select up to 3 sources for comparison
        int num_sources = min(3, sample_size);
        random_device rd;
        mt19937 gen(rd());
        uniform_int_distribution<> dis(0, graph.size() - 1);
        
        unordered_set<int> selected;
        while (selected.size() < num_sources) {
            int source = dis(gen);
            if (selected.find(source) == selected.end()) {
                selected.insert(source);
                sources.push_back(source);
            }
        }
    }
    
    cout << "Selected source vertices: ";
    for (int src : sources) cout << src << " ";
    cout << "\n\n";
    
    // Ask for visualization type
    cout << "Select visualization type:\n";
    cout << "1. Compare all heap types for one source\n";
    cout << "2. Compare same heap across different sources\n";
    cout << "3. Detailed view of specific heap\n";
    cout << "Enter choice (1-3, default 1): ";
    
    string viz_choice;
    getline(cin, viz_choice);
    int choice = viz_choice.empty() ? 1 : stoi(viz_choice);
    
    vector<string> heap_types = {"binary", "fibonacci", "hollow"};
    
    if (choice == 1) {
        // Compare all heap types for first source
        HeapEvolutionVisualizer::compare_heap_evolutions(graph, sources[0], heap_types);
    }
    else if (choice == 2) {
        // Compare same heap across sources
        cout << "\nSelect heap type to compare:\n";
        cout << "1. Binary Heap\n";
        cout << "2. Fibonacci Heap\n";
        cout << "3. Hollow Heap\n";
        cout << "Enter choice (1-3): ";
        
        string heap_choice;
        getline(cin, heap_choice);
        int heap_idx = heap_choice.empty() ? 0 : stoi(heap_choice) - 1;
        
        if (heap_idx >= 0 && heap_idx < heap_types.size()) {
            // Run for each source
            for (int src : sources) {
                cout << "\n" << string(80, '*') << "\n";
                cout << heap_types[heap_idx] << " HEAP - Source: " << src << "\n";
                cout << string(80, '*') << "\n";
                
                bool show_details = (graph.size() <= 100);
                HeapEvolutionVisualizer::visualize_single_heap(graph, src, heap_types[heap_idx], show_details);
            }
        }
    }
    else if (choice == 3) {
        // Detailed view of specific heap
        cout << "\nSelect heap type for detailed view:\n";
        cout << "1. Binary Heap\n";
        cout << "2. Fibonacci Heap\n";
        cout << "3. Hollow Heap\n";
        cout << "Enter choice (1-3): ";
        
        string heap_choice;
        getline(cin, heap_choice);
        int heap_idx = heap_choice.empty() ? 0 : stoi(heap_choice) - 1;
        
        if (heap_idx >= 0 && heap_idx < heap_types.size()) {
            bool show_details = true;
            HeapEvolutionVisualizer::visualize_single_heap(graph, sources[0], heap_types[heap_idx], show_details);
        }
    }
    
    cout << "\n" << string(80, '=') << "\n";
    cout << "HEAP EVOLUTION VISUALIZATION COMPLETED!\n\n";
    cout << "Files generated:\n";
    cout << "- CSV files with evolution data for each heap\n";
    cout << "- Python script for plotting (plot_heap_evolution.py)\n";
    cout << "- Run: python plot_heap_evolution.py to generate plots\n\n";
    cout << string(80, '=') << "\n";
}
/*
 ===============================
 Main Program
 ===============================
*/

int main() {
    cout << "================================================================================\n";
    cout << "  HEAP PERFORMANCE ANALYSIS FOR SAMPLED ALL-PAIRS SHORTEST PATH\n";
    cout << "================================================================================\n\n";
    
    // Experiment selection
    cout << "Select experiment to run:\n";
    cout << "1. Sampled APSP Comparison (Experiment A)\n";
    cout << "2. Operation Profiling (Experiment B)\n";
    cout << "3. Run both experiments\n";
    cout << "4. Heap Evolution Visualization\n";
    cout << "Enter choice (1-4, default 1): ";
    
    string choice_input;
    getline(cin, choice_input);
    int choice = choice_input.empty() ? 1 : stoi(choice_input);
    
    if (choice == 2 || choice == 3) {
        OperationProfiler::run_operation_profiling_experiment();
        
        if (choice == 2) {
            return 0;
        }
    }
    
    if (choice == 1 || choice == 3 || choice == 4) {
        string filename;
        cout << "\nEnter graph file path: ";
        getline(cin, filename);
        
        if (filename.empty()) {
            filename = "graph_data.txt";
            cout << "Using default file: " << filename << endl;
        }
        
        Graph graph;
        int max_vertex;
        size_t edge_count;
        
        cout << "Loading graph..." << endl;
        if (!GraphLoader::load_graph(filename, graph, max_vertex, edge_count)) {
            cerr << "Failed to load graph. Exiting." << endl;
            return 1;
        }
        
        cout << "Graph loaded successfully!\n";
        cout << "Vertices: " << graph.size() << ", Edges: " << edge_count << "\n\n";
        
        // Get sample size from user with validations
        int sample_size;
        while (true) {
            cout << "Enter sample size (number of vertices to run Dijkstra from): ";
            string sample_input;
            getline(cin, sample_input);
            
            if (sample_input.empty()) {
                // Default sample sizes based on graph size
                if (graph.size() <= 100) {
                    sample_size = graph.size();
                    cout << "Using all " << sample_size << " vertices (default for small graph).\n";
                } else if (graph.size() <= 1000) {
                    sample_size = 100;
                    cout << "Using default sample size of " << sample_size << " vertices.\n";
                } else {
                    sample_size = 50;
                    cout << "Using default sample size of " << sample_size << " vertices for large graph.\n";
                }
                break;
            }
            
            try {
                sample_size = stoi(sample_input);
                
                // Validate sample size
                if (sample_size <= 0) {
                    cout << "Error: Sample size must be positive. Please try again.\n";
                    continue;
                }
                
                if (sample_size > graph.size()) {
                    cout << "Error: Sample size (" << sample_size << ") cannot exceed total vertices (" 
                        << graph.size() << "). Please try again.\n";
                    continue;
                }
                
                if (sample_size > 1000) {
                    cout << "Warning: Sample size of " << sample_size << " is large. ";
                    cout << "This may take significant time. Continue? (y/n): ";
                    string confirm;
                    getline(cin, confirm);
                    if (confirm != "y" && confirm != "Y") {
                        cout << "Please enter a smaller sample size.\n";
                        continue;
                    }
                }
                
                // Additional validation for very small graphs
                if (graph.size() <= 100 && sample_size < graph.size()) {
                    cout << "Note: Graph is small (" << graph.size() << " vertices). ";
                    cout << "Consider using all vertices for complete analysis? (y/n): ";
                    string use_all;
                    getline(cin, use_all);
                    if (use_all == "y" || use_all == "Y") {
                        sample_size = graph.size();
                        cout << "Using all " << sample_size << " vertices.\n";
                    }
                }
                
                cout << "Using sample size of " << sample_size << " vertices.\n";
                break;
                
            } catch (const invalid_argument& e) {
                cout << "Error: Invalid input. Please enter a valid integer.\n";
            } catch (const out_of_range& e) {
                cout << "Error: Number is too large. Please enter a smaller number.\n";
            }
        }
        
        if (choice == 4) {
            run_heap_evolution_experiment(graph, sample_size);
            return 0;
        }
        vector<string> heap_types = {"binary", "fibonacci", "hollow"};
        vector<ExperimentMetrics> results;
        
        cout << "\nRunning Sampled APSP experiments..." << endl;
        for (const auto& heap_type : heap_types) {
            cout << "\nTesting " << heap_type << " heap..." << endl;
            
            try {
                auto metrics = APSPExperimentRunner::run_apsp_experiment(graph, heap_type, sample_size);
                results.push_back(metrics);
                cout << "  Completed in " << metrics.total_runtime_ms / 1000.0 << " seconds" << endl;
            } catch (const exception& e) {
                cerr << "  Error with " << heap_type << " heap: " << e.what() << endl;
            }
        }
        
        APSPExperimentRunner::print_metrics(results);
        APSPExperimentRunner::save_to_file(results, "sampled_apsp_results.csv");
    }
    
    cout << "\n================================================================================\n";
    cout << "All experiments completed successfully!\n";
    cout << "Results saved to CSV files.\n";
    cout << "================================================================================\n";
    
    return 0;
}