#pragma once
/*
 * ================================================================
 *  DSA.h  —  Custom Data Structures (implemented from scratch)
 * ================================================================
 *  1. LinkedList<T>    — singly linked list with templated nodes
 *  2. MinHeap          — binary min-heap for Dijkstra's algorithm
 *  3. HashTable        — separate chaining hash table (Rider lookup)
 *  4. DynamicArray<T>  — resizable array (no std::vector)
 * ================================================================
 *  Restriction: NO built-in STL containers used here.
 * ================================================================
 */

#include "Types.h"
#include <cstring>
#include <stdexcept>

// ════════════════════════════════════════════
//  1. LINKED LIST  (templated, singly-linked)
// ════════════════════════════════════════════
template<typename T>
struct LLNode {
    T        data;
    LLNode*  next;
    explicit LLNode(const T& d) : data(d), next(nullptr) {}
};

template<typename T>
class LinkedList {
public:
    LLNode<T>* head;
    LLNode<T>* tail;
    int        sz;

    LinkedList() : head(nullptr), tail(nullptr), sz(0) {}

    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;
    ~LinkedList() { clear(); }

    // O(1) append at back
    void pushBack(const T& val) {
        LLNode<T>* node = new LLNode<T>(val);
        if (!tail) { head = tail = node; }
        else { tail->next = node; tail = node; }
        sz++;
    }

    // O(1) prepend at front
    void pushFront(const T& val) {
        LLNode<T>* node = new LLNode<T>(val);
        node->next = head;
        head = node;
        if (!tail) tail = node;
        sz++;
    }

    // O(1) remove from front, returns false if empty
    bool popFront(T& out) {
        if (!head) return false;
        LLNode<T>* tmp = head;
        out = tmp->data;
        head = head->next;
        if (!head) tail = nullptr;
        delete tmp;
        sz--;
        return true;
    }

    // O(n) remove node with matching key (requires == operator on T or custom lambda)
    // Simple version: remove first node where predicate is true
    template<typename Pred>
    bool removeIf(Pred pred) {
        LLNode<T>* prev = nullptr;
        LLNode<T>* cur  = head;
        while (cur) {
            if (pred(cur->data)) {
                if (prev) prev->next = cur->next;
                else      head       = cur->next;
                if (cur == tail) tail = prev;
                delete cur;
                sz--;
                return true;
            }
            prev = cur;
            cur  = cur->next;
        }
        return false;
    }

    // O(n) find node where predicate is true
    template<typename Pred>
    LLNode<T>* findIf(Pred pred) const {
        for (LLNode<T>* cur = head; cur; cur = cur->next)
            if (pred(cur->data)) return cur;
        return nullptr;
    }

    bool isEmpty() const { return sz == 0; }
    int  size()    const { return sz; }

    void clear() {
        LLNode<T>* cur = head;
        while (cur) {
            LLNode<T>* tmp = cur->next;
            delete cur;
            cur = tmp;
        }
        head = tail = nullptr;
        sz = 0;
    }

    // For ranged for-loops
    LLNode<T>* begin() const { return head; }
    LLNode<T>* end()   const { return nullptr; }
};

// ════════════════════════════════════════════
//  2. MIN-HEAP  (array-based, for Dijkstra)
// ════════════════════════════════════════════
struct HeapNode {
    int dist;
    int city;
    bool operator<(const HeapNode& o) const { return dist < o.dist; }
};

class MinHeap {
    HeapNode* arr;
    int       sz;
    int       cap;

    void swap(int a, int b) {
        HeapNode t = arr[a]; arr[a] = arr[b]; arr[b] = t;
    }

    void heapifyUp(int i) {
        while (i > 0) {
            int p = (i - 1) / 2;
            if (arr[p].dist <= arr[i].dist) break;
            swap(p, i);
            i = p;
        }
    }

    void heapifyDown(int i) {
        while (true) {
            int smallest = i;
            int l = 2*i+1, r = 2*i+2;
            if (l < sz && arr[l].dist < arr[smallest].dist) smallest = l;
            if (r < sz && arr[r].dist < arr[smallest].dist) smallest = r;
            if (smallest == i) break;
            swap(i, smallest);
            i = smallest;
        }
    }

    void resize() {
        cap *= 2;
        HeapNode* newArr = new HeapNode[cap];
        for (int i = 0; i < sz; i++) newArr[i] = arr[i];
        delete[] arr;
        arr = newArr;
    }

public:
    MinHeap(int initCap = 64) : sz(0), cap(initCap > 0 ? initCap : 1) {
        arr = new HeapNode[cap];
    }
    MinHeap(const MinHeap&) = delete;
    MinHeap& operator=(const MinHeap&) = delete;
    ~MinHeap() { delete[] arr; }

    void insert(int dist, int city) {
        if (sz == cap) resize();
        arr[sz++] = {dist, city};
        heapifyUp(sz - 1);
    }

    HeapNode extractMin() {
        if (sz == 0) return {INF, -1};
        HeapNode top = arr[0];
        arr[0] = arr[--sz];
        if (sz > 0) heapifyDown(0);
        return top;
    }

    bool isEmpty() const { return sz == 0; }
    int  size()    const { return sz; }
};

// ════════════════════════════════════════════
//  3. HASH TABLE  (separate chaining, int key → Rider*)
// ════════════════════════════════════════════
struct HTBucket {
    int    key;
    Rider* value;
    HTBucket* next;
    HTBucket(int k, Rider* v) : key(k), value(v), next(nullptr) {}
};

class HashTable {
    static const int TABLE_SIZE = 31;  // small prime (at most ~20 riders)
    HTBucket* buckets[TABLE_SIZE];
    int sz;

    int hashFn(int key) const {
        return ((key % TABLE_SIZE) + TABLE_SIZE) % TABLE_SIZE;
    }

public:
    HashTable() : sz(0) {
        for (int i = 0; i < TABLE_SIZE; i++) buckets[i] = nullptr;
    }
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;
    ~HashTable() {
        for (int i = 0; i < TABLE_SIZE; i++) {
            HTBucket* cur = buckets[i];
            while (cur) {
                HTBucket* tmp = cur->next;
                delete cur;
                cur = tmp;
            }
        }
    }

    // Insert or update
    void insert(int key, Rider* val) {
        int idx = hashFn(key);
        for (HTBucket* cur = buckets[idx]; cur; cur = cur->next) {
            if (cur->key == key) { cur->value = val; return; }
        }
        HTBucket* node = new HTBucket(key, val);
        node->next = buckets[idx];
        buckets[idx] = node;
        sz++;
    }

    // O(1) average search
    Rider* search(int key) const {
        int idx = hashFn(key);
        for (HTBucket* cur = buckets[idx]; cur; cur = cur->next)
            if (cur->key == key) return cur->value;
        return nullptr;
    }

    // O(1) average delete
    bool remove(int key) {
        int idx = hashFn(key);
        HTBucket* prev = nullptr;
        HTBucket* cur  = buckets[idx];
        while (cur) {
            if (cur->key == key) {
                if (prev) prev->next = cur->next;
                else      buckets[idx] = cur->next;
                delete cur;
                sz--;
                return true;
            }
            prev = cur;
            cur  = cur->next;
        }
        return false;
    }

    int size() const { return sz; }

    // Iterate over all entries
    template<typename Fn>
    void forEach(Fn fn) const {
        for (int i = 0; i < TABLE_SIZE; i++)
            for (HTBucket* cur = buckets[i]; cur; cur = cur->next)
                fn(cur->key, cur->value);
    }
};

// ════════════════════════════════════════════
//  4. DYNAMIC ARRAY  (resizable, like std::vector but custom)
// ════════════════════════════════════════════
template<typename T>
class DynamicArray {
    T*  data;
    int sz;
    int cap;

    void grow() {
        cap = (cap == 0) ? 4 : cap * 2;
        T* newData = new T[cap];
        for (int i = 0; i < sz; i++) newData[i] = data[i];
        delete[] data;
        data = newData;
    }

public:
    DynamicArray() : data(nullptr), sz(0), cap(0) {}
    DynamicArray(const DynamicArray&) = delete;
    DynamicArray& operator=(const DynamicArray&) = delete;
    ~DynamicArray() { delete[] data; }

    void pushBack(const T& val) {
        if (sz == cap) {
            // val can refer to an element of the old buffer.
            T copy = val;
            grow();
            data[sz++] = copy;
        } else {
            data[sz++] = val;
        }
    }

    void popBack() { if (sz > 0) sz--; }

    T& operator[](int i)             { return data[i]; }
    const T& operator[](int i) const { return data[i]; }

    int  size()    const { return sz; }
    bool isEmpty() const { return sz == 0; }

    void clear() { sz = 0; }

    // Simple insertion sort (for sorting by distance, ETA, etc.)
    template<typename Cmp>
    void sort(Cmp cmp) {
        for (int i = 1; i < sz; i++) {
            T key = data[i];
            int j = i - 1;
            while (j >= 0 && cmp(key, data[j])) {
                data[j+1] = data[j];
                j--;
            }
            data[j+1] = key;
        }
    }
};
