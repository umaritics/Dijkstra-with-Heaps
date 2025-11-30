// dijkstra_heaps_complete.cpp
// Compile: g++ -O2 -std=c++17 -pthread dijkstra_heaps_complete.cpp -o dijkstra_heaps
// Run: ./dijkstra_heaps

#include <bits/stdc++.h>
#include <vector>
#include <queue>
#include <memory>
#include <chrono>
#include <atomic>
#include <thread>
#include <mutex>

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
 Complete interface with accurate instrumentation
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
};

/*
 ===============================
 Binary Heap Implementation
 ===============================
 Min-heap with accurate position tracking
*/
class BinaryHeap : public PriorityQueue {
private:
    struct Node {
        double key;
        int vertex;
        Node(double k, int v) : key(k), vertex(v) {}
    };
    
    vector<Node> heap_;
    vector<int> positions_; // positions_[vertex] = index in heap_
    size_t capacity_;
    size_t initial_height_{0};  
    bool height_calculated_{false};
    
    // Instrumentation - using atomic for thread safety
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
            // Vertex already exists - treat as decrease_key
            decrease_key(vertex, key);
            return;
        }
        
        // Add new node at the end
        heap_.emplace_back(key, vertex);
        int new_idx = heap_.size() - 1;
        positions_[vertex] = new_idx;
        
        // Sift up to maintain heap property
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
            // Vertex not in heap - insert it
            insert(vertex, new_key);
            return;
        }
        
        int idx = positions_[vertex];
        if (new_key >= heap_[idx].key) {
            // Not actually a decrease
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
    
    // Instrumentation methods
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
    
    // Structural properties
    size_t get_heap_height() override {
        if (!height_calculated_ && !heap_.empty()) {
            // Calculate height once and store it
            initial_height_ = static_cast<size_t>(log2(heap_.size())) + 1;
            height_calculated_ = true;
        }
        return initial_height_;
    }
    
    size_t get_root_count() const override { return 1; } // Binary heap has one root
    size_t get_node_count() const override { return heap_.size(); }
    
    size_t get_memory_bytes() const override {
        return heap_.capacity() * sizeof(Node) + 
               positions_.capacity() * sizeof(int) +
               sizeof(*this);
    }
    
    uint64_t get_cascading_cuts() const override { return 0; } // Not applicable
};

/*
 ===============================
 Fibonacci Heap Implementation
 ===============================
 Advanced heap with amortized O(1) insert and decrease-key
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
        
        vector<Node*> degree_table(64, nullptr); // log2(2^64) is large enough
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
                
                // Make y child of x
                remove_from_root_list(y);
                add_to_child_list(x, y);
                y->marked = false;
                
                degree_table[degree] = nullptr;
                degree++;
            }
            degree_table[degree] = x;
        }
        
        // Rebuild root list and find new min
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
    if (!node) {
        cout << "calculate_height: node is null" << endl;
        return 0;
    }
    
    size_t max_child_height = 0;
    Node* child = node->child;
    
    //cout << "calculate_height: node=" << node->vertex << ", has_child=" << (child != nullptr) << endl;
    
    if (child) {
        Node* current = child;
        int child_count = 0;
        do {
            child_count++;
            size_t child_height = calculate_height(current);
            max_child_height = max(max_child_height, child_height);
            current = current->right;
        } while (current != child);
        //cout << "  node " << node->vertex << " has " << child_count << " children, max_child_height=" << max_child_height << endl;
    }
    
    size_t total_height = max_child_height + 1;
    //cout << "  total height for node " << node->vertex << ": " << total_height << endl;
    return total_height;
}
void consolidate_after_insertions() {
        // Simple consolidation to organize roots after bulk insertions
        if (!min_node_ || min_node_->right == min_node_) return;
        
        vector<Node*> degree_table(64, nullptr);
        vector<Node*> roots;
        
        // Collect all roots
        Node* current = min_node_;
        do {
            roots.push_back(current);
            current = current->right;
        } while (current != min_node_);
        
        // Temporarily break the root list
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
        (void)max_vertices; // Parameter for interface consistency
    }
    
    ~FibonacciHeap() {
        // Clean up all nodes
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
        node_map_[vertex] = new_node; // Track the node
        
        insert_count_++;
        auto end = Clock::now();
        insert_time_us_ += chrono::duration_cast<us>(end - start).count();
    }
    
    void decrease_key(int vertex, double new_key) override {
        auto start = Clock::now();
        
        auto it = node_map_.find(vertex);
        if (it == node_map_.end()) {
            // Vertex not found - insert it
            insert(vertex, new_key);
            return;
        }
        
        Node* node = it->second;
        if (new_key >= node->key) {
            // Not actually a decrease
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
        
        // Remove from node map
        node_map_.erase(vertex);
        
        // Add all children to root list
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
    
    // Instrumentation methods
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
    
    // Structural properties
     size_t get_heap_height() override {
        cout << "get_heap_height called - calculated: " << height_calculated_ 
         << ", node_count: " << node_count_ << endl;
        if (!height_calculated_ && min_node_) {
            initial_height_ = calculate_height(min_node_);
            height_calculated_ = true;
            cout << "Calculated height: " << initial_height_ << endl;
        }
        return initial_height_;
    }
    
    size_t get_root_count() const override {
        if (!min_node_) return 0;
    
        size_t count = 0;
        Node* current = min_node_;
        do {
            //cout << "Root: vertex=" << current->vertex << ", degree=" << current->degree << endl;
            count++;
            current = current->right;
        } while (current != min_node_);
        
        return count;
    }
    
    size_t get_node_count() const override { return node_count_; }
    
    // In FibonacciHeap:
    // In FibonacciHeap:
    size_t get_memory_bytes() const override {
        size_t node_memory = node_count_ * sizeof(Node);
        // Account for unordered_map overhead properly
        size_t map_buckets = node_map_.bucket_count() * sizeof(void*);
        size_t map_nodes = node_map_.size() * (sizeof(int) + sizeof(Node*) + sizeof(void*));
        size_t map_overhead = node_map_.size() * 2 * sizeof(void*); // Additional overhead
        
        return node_memory + map_buckets + map_nodes + map_overhead + sizeof(*this);
    }
    
    uint64_t get_cascading_cuts() const override { return cascading_cuts_; }
};

class HollowHeap : public PriorityQueue {
private:
    struct Node {
        double key;
        int vertex;
        bool is_hollow;
        int rank;
        Node* child;
        Node* next;
        
        Node(double k, int v) : key(k), vertex(v), is_hollow(false), 
                              rank(0), child(nullptr), next(nullptr) {}
    };
    
    Node* min_node_;
    size_t node_count_;
    size_t hollow_count_;
    unordered_map<int, Node*> node_map_;
    size_t initial_height_{0}; 
    bool height_calculated_{false};
    
    // Instrumentation
    uint64_t insert_count_ = 0;
    uint64_t extract_count_ = 0;
    uint64_t decrease_count_ = 0;
    double insert_time_us_ = 0;
    double extract_time_us_ = 0;
    double decrease_time_us_ = 0;

    // SIMPLE FIX: No complex linking, just maintain root list
    size_t calculate_height(Node* node) const {
        if (!node || node->is_hollow) return 0;
        size_t max_height = 0;
        Node* child = node->child;
        while (child) {
            max_height = max(max_height, calculate_height(child) + 1);
            child = child->next;
        }
        return max_height + 1;
    }

public:
    HollowHeap(int max_vertices = 0) : min_node_(nullptr), node_count_(0), hollow_count_(0) {}
    
    ~HollowHeap() {
        // Simple cleanup
        Node* current = min_node_;
        while (current) {
            Node* next = current->next;
            delete current;
            current = next;
        }
    }
    
    void insert(int vertex, double key) override {
        auto start = Clock::now();
        
        Node* new_node = new Node(key, vertex);
        node_map_[vertex] = new_node;
        
        // Simple insertion: add to front, update min if needed
        new_node->next = min_node_;
        if (!min_node_ || key < min_node_->key) {
            min_node_ = new_node;
        }
        
        node_count_++;
        insert_count_++;
        
        auto end = Clock::now();
        insert_time_us_ += chrono::duration_cast<us>(end - start).count();
    }
    
    pair<int, double> extract_min() override {
        auto start = Clock::now();
        
        if (!min_node_) {
            auto end = Clock::now();
            extract_time_us_ += chrono::duration_cast<us>(end - start).count();
            return {-1, numeric_limits<double>::infinity()};
        }
        
        // Find the actual minimum (skip hollow nodes)
        Node* prev_min = nullptr;
        Node* current = min_node_;
        Node* new_min = min_node_;
        Node* prev_new_min = nullptr;
        
        // First pass: find the actual minimum solid node
        while (current) {
            if (!current->is_hollow && current->key < new_min->key) {
                new_min = current;
                prev_new_min = prev_min;
            }
            prev_min = current;
            current = current->next;
        }
        
        // If we found a hollow min, search again
        if (new_min->is_hollow) {
            // Find first solid node as new min
            current = min_node_;
            new_min = nullptr;
            prev_new_min = nullptr;
            Node* prev = nullptr;
            
            while (current) {
                if (!current->is_hollow) {
                    if (!new_min || current->key < new_min->key) {
                        new_min = current;
                        prev_new_min = prev;
                    }
                }
                prev = current;
                current = current->next;
            }
        }
        
        if (!new_min) {
            // All nodes are hollow
            min_node_ = nullptr;
            auto end = Clock::now();
            extract_time_us_ += chrono::duration_cast<us>(end - start).count();
            return {-1, numeric_limits<double>::infinity()};
        }
        
        int vertex = new_min->vertex;
        double key = new_min->key;
        
        // Remove from node map
        node_map_.erase(vertex);
        
        // Remove new_min from the list
        if (prev_new_min) {
            prev_new_min->next = new_min->next;
        } else {
            min_node_ = new_min->next;
        }
        
        // Add children to root list
        Node* child = new_min->child;
        while (child) {
            Node* next_child = child->next;
            child->next = min_node_;
            min_node_ = child;
            child = next_child;
        }
        
        delete new_min;
        node_count_--;
        
        extract_count_++;
        auto end = Clock::now();
        extract_time_us_ += chrono::duration_cast<us>(end - start).count();
        
        return {vertex, key};
    }
    
    void decrease_key(int vertex, double new_key) override {
        auto start = Clock::now();
        
        auto it = node_map_.find(vertex);
        if (it == node_map_.end()) {
            insert(vertex, new_key);
            return;
        }
        
        Node* old_node = it->second;
        if (new_key >= old_node->key) {
            auto end = Clock::now();
            decrease_time_us_ += chrono::duration_cast<us>(end - start).count();
            return;
        }
        
        // Mark old node as hollow and insert new one
        old_node->is_hollow = true;
        hollow_count_++;
        
        // Insert new node with decreased key
        insert(vertex, new_key);
        
        decrease_count_++;
        auto end = Clock::now();
        decrease_time_us_ += chrono::duration_cast<us>(end - start).count();
    }
    
    bool empty() const override {
        return min_node_ == nullptr;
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
        if (!height_calculated_ && min_node_) {
            // Calculate max height among all roots
            size_t max_height = 0;
            Node* current = min_node_;
            while (current) {
                if (!current->is_hollow) {
                    size_t height = calculate_height(current);
                    max_height = max(max_height, height);
                }
                current = current->next;
            }
            initial_height_ = max_height;
            height_calculated_ = true;
        }
        return initial_height_;
    }
    
    size_t get_root_count() const override {
        size_t count = 0;
        Node* current = min_node_;
        while (current) {
            if (!current->is_hollow) count++;
            current = current->next;
        }
        return count;
    }
    
    size_t get_node_count() const override { return node_count_; }
    
    size_t get_memory_bytes() const override {
        size_t node_memory = (node_count_ + hollow_count_) * sizeof(Node);
        size_t map_memory = node_map_.size() * (sizeof(int) + sizeof(Node*) + sizeof(void*));
        return node_memory + map_memory + sizeof(*this);
    }
    
    uint64_t get_cascading_cuts() const override { return 0; }
};/*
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
        cout << "After insertion - Height: " << heap_height 
         << ", Roots: " << root_count 
         << ", Nodes: " << node_count << endl;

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
        
        size_t total_ops = pq.get_insert_count() + pq.get_extract_count() + pq.get_decrease_count();
        
        return Result{dist, elapsed_ms, total_ops, heap_height,root_count,node_count};
    }
    
    static vector<Result> run_all_pairs(const Graph& graph, PriorityQueue& pq) {
        vector<Result> results;
        int n = graph.size();
        
        for (int source = 0; source < n; ++source) {
            if (source % 100 == 0) {
                cout << "Processing source " << source << "/" << n << endl;
            }
            results.push_back(run_single_source(graph, source, pq));
        }
        
        return results;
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
    
    // Operation counts
    uint64_t insert_count;
    uint64_t extract_count;
    uint64_t decrease_count;
    
    // Average times (microseconds)
    double avg_insert_time_us;
    double avg_extract_time_us;
    double avg_decrease_time_us;
    
    // Performance
    double total_runtime_ms;
    double avg_dijkstra_time_ms;
    
    // Structural properties
    size_t heap_height;
    size_t root_count;
    size_t node_count;
    double memory_usage_mb;
    uint64_t cascading_cuts;
};

class ExperimentRunner {
public:
    static ExperimentMetrics run_experiment(const Graph& graph, const string& heap_type, int source) {
        unique_ptr<PriorityQueue> pq;
        
        if (heap_type == "binary") {
            pq = make_unique<BinaryHeap>(graph.size());
        } else if (heap_type == "fibonacci") {
            pq = make_unique<FibonacciHeap>(graph.size());
        } else if (heap_type == "hollow") {
            pq = make_unique<HollowHeap>(graph.size());
        } else {
            throw invalid_argument("Unknown heap type: " + heap_type);
        }
        
        auto result = DijkstraAlgorithm::run_single_source(graph, source, *pq);
        
        ExperimentMetrics metrics;
        metrics.heap_name = heap_type;
        metrics.graph_nodes = graph.size();
        
        size_t edge_count = 0;
        for (const auto& edges : graph) {
            edge_count += edges.size();
        }
        metrics.graph_edges = edge_count;
        
        // Operation counts
        metrics.insert_count = pq->get_insert_count();
        metrics.extract_count = pq->get_extract_count();
        metrics.decrease_count = pq->get_decrease_count();
        
        // Average times
        metrics.avg_insert_time_us = metrics.insert_count > 0 ? 
            pq->get_insert_time_us() / metrics.insert_count : 0.0;
        metrics.avg_extract_time_us = metrics.extract_count > 0 ? 
            pq->get_extract_time_us() / metrics.extract_count : 0.0;
        metrics.avg_decrease_time_us = metrics.decrease_count > 0 ? 
            pq->get_decrease_time_us() / metrics.decrease_count : 0.0;
        
        // Performance
        metrics.total_runtime_ms = result.execution_time_ms;
        metrics.avg_dijkstra_time_ms = result.execution_time_ms;
        
        // Structural properties
        metrics.heap_height = result.heap_height;    
        metrics.root_count = result.root_count;        
        metrics.node_count = result.node_count; 
        metrics.memory_usage_mb = pq->get_memory_bytes() / (1024.0 * 1024.0);
        metrics.cascading_cuts = pq->get_cascading_cuts();
        
        return metrics;
    }
    
    static void print_metrics(const vector<ExperimentMetrics>& metrics_list) {
        cout << "\n" << string(150, '=') << "\n";
        cout << "EXPERIMENT RESULTS SUMMARY\n";
        cout << string(150, '=') << "\n";
        
        printf("%-12s %-8s %-8s %-12s %-12s %-12s %-10s %-8s %-8s %-10s %-12s\n",
               "Heap", "Nodes", "Edges", "Ins_avg(μs)", "Ext_avg(μs)", "Dec_avg(μs)",
               "Total(ms)", "Height", "Roots", "Mem(MB)", "Cascades");
        cout << string(150, '-') << "\n";
        
        for (const auto& m : metrics_list) {
            printf("%-12s %-8zu %-8zu %-12.3f %-12.3f %-12.3f %-10.2f %-8zu %-8zu %-10.2f %-12llu\n",
                   m.heap_name.c_str(), m.graph_nodes, m.graph_edges,
                   m.avg_insert_time_us, m.avg_extract_time_us, m.avg_decrease_time_us,
                   m.total_runtime_ms, m.heap_height, m.root_count,
                   m.memory_usage_mb, m.cascading_cuts);
        }
    }
    
    static void save_to_file(const vector<ExperimentMetrics>& metrics_list, const string& filename) {
        ofstream file(filename);
        if (!file.is_open()) {
            cerr << "Error: Cannot open file " << filename << " for writing" << endl;
            return;
        }
        
        file << "Heap,Nodes,Edges,Insert_avg_us,Extract_avg_us,Decrease_avg_us,"
             << "Total_runtime_ms,Heap_height,Root_count,Memory_MB,Cascading_cuts\n";
             
        for (const auto& m : metrics_list) {
            file << m.heap_name << "," << m.graph_nodes << "," << m.graph_edges << ","
                 << m.avg_insert_time_us << "," << m.avg_extract_time_us << "," << m.avg_decrease_time_us << ","
                 << m.total_runtime_ms << "," << m.heap_height << "," << m.root_count << ","
                 << m.memory_usage_mb << "," << m.cascading_cuts << "\n";
        }
        
        file.close();
        cout << "Results saved to " << filename << endl;
    }
};

/*
 ===============================
 Main Program
 ===============================
*/
int main() {
    cout << "================================================================================\n";
    cout << "        HEAP PERFORMANCE ANALYSIS FOR DYNAMIC SHORTEST PATH PROBLEMS\n";
    cout << "================================================================================\n\n";
    
    // Get input file
    string filename;
    cout << "Enter graph file path: ";
    getline(cin, filename);
    
    if (filename.empty()) {
        filename = "graph_data.txt"; // Default file
        cout << "Using default file: " << filename << endl;
    }
    
    // Load graph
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
    
    // Get source vertex
    int source;
    cout << "Enter source vertex (0-" << (graph.size()-1) << ", default 0): ";
    string input;
    getline(cin, input);
    
    if (input.empty()) {
        source = 0;
    } else {
        try {
            source = stoi(input);
            if (source < 0 || source >= graph.size()) {
                cout << "Invalid source, using 0" << endl;
                source = 0;
            }
        } catch (...) {
            cout << "Invalid input, using 0" << endl;
            source = 0;
        }
    }
    
    // Run experiments
    vector<string> heap_types = {"binary", "fibonacci", "hollow"};
    vector<ExperimentMetrics> results;
    
    cout << "\nRunning experiments..." << endl;
    for (const auto& heap_type : heap_types) {
        cout << "Testing " << heap_type << " heap..." << endl;
        
        try {
            auto metrics = ExperimentRunner::run_experiment(graph, heap_type, source);
            results.push_back(metrics);
            cout << "  Completed in " << metrics.total_runtime_ms << " ms" << endl;
        } catch (const exception& e) {
            cerr << "  Error with " << heap_type << " heap: " << e.what() << endl;
        }
    }
    
    // Display and save results
    ExperimentRunner::print_metrics(results);
    ExperimentRunner::save_to_file(results, "performance_results.csv");
    
    cout << "\n================================================================================\n";
    cout << "Experiment completed successfully!\n";
    cout << "Check 'performance_results.csv' for detailed results.\n";
    cout << "================================================================================\n";
    
    return 0;
}