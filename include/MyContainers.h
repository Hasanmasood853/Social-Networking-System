#pragma once
#include "MyVector.h"
#include "MyLinkedList.h"

template <typename T>
class MyStack {
private:
    MyVector<T> data;
    int maxSize;
public:
    MyStack(int maxSz = 1000) : maxSize(maxSz) {
        if (maxSz < 1) throw std::invalid_argument("Stack capacity must be positive");
    }

    // A full undo stack discards its oldest action.
    void push(const T& val) {
        if (data.size() >= maxSize) data.removeAt(0);
        data.push_back(val);
    }

    void pop() {
        if (!data.empty()) data.pop_back();
    }

    T& top() { return data[data.size() - 1]; }
    const T& top() const { return data[data.size() - 1]; }

    bool empty() const { return data.empty(); }
    int size() const { return data.size(); }
    void clear() { data.clear(); }
};

template <typename T>
class MyQueue {
private:
    MyLinkedList<T> list;
public:
    void enqueue(const T& val) { list.push_back(val); }

    void dequeue() { list.pop_front(); }

    T& front() {
        if (empty()) throw std::out_of_range("Queue is empty");
        return list.getHead()->data;
    }
    const T& front() const {
        if (empty()) throw std::out_of_range("Queue is empty");
        return list.getHead()->data;
    }

    bool empty() const { return list.empty(); }
    int size() const { return list.size(); }
    void clear() { list.clear(); }
};

template <typename T>
class MyMinHeap {
public:
    struct Entry {
        double priority;
        T value;
        int tieKey;
        Entry() : priority(0), value(), tieKey(0) {}
        Entry(double p, const T& v, int tie = 0) : priority(p), value(v), tieKey(tie) {}
        bool operator<(const Entry& o) const { return priority < o.priority; }
        bool operator>(const Entry& o) const { return priority > o.priority; }
    };

private:
    MyVector<Entry> heap;

    int parent(int i) { return (i - 1) / 2; }
    int left(int i)   { return 2 * i + 1; }
    int right(int i)  { return 2 * i + 2; }

    void swap(int a, int b) {
        Entry tmp = heap[a];
        heap[a] = heap[b];
        heap[b] = tmp;
    }

    static bool before(const Entry& a, const Entry& b) {
        return a.priority < b.priority || (a.priority == b.priority && a.tieKey < b.tieKey);
    }

    void siftUp(int i) {
        while (i > 0 && before(heap[i], heap[parent(i)])) {
            swap(i, parent(i));
            i = parent(i);
        }
    }

    void siftDown(int i) {
        int n = heap.size();
        while (true) {
            int smallest = i;
            int l = left(i), r = right(i);
            if (l < n && before(heap[l], heap[smallest])) smallest = l;
            if (r < n && before(heap[r], heap[smallest])) smallest = r;
            if (smallest == i) break;
            swap(i, smallest);
            i = smallest;
        }
    }

public:
    void push(double priority, const T& val, int tieKey = 0) {
        heap.push_back(Entry(priority, val, tieKey));
        siftUp(heap.size() - 1);
    }

    Entry top() const { return heap[0]; }

    void pop() {
        if (heap.empty()) return;
        heap[0] = heap[heap.size() - 1];
        heap.pop_back();
        if (!heap.empty()) siftDown(0);
    }

    bool empty() const { return heap.empty(); }
    int size() const { return heap.size(); }
    void clear() { heap.clear(); }

    // Finding the entry is O(n); restoring heap order is O(log n).
    void decreaseKey(const T& val, double newPriority) {
        for (int i = 0; i < heap.size(); i++) {
            if (heap[i].value == val) {
                if (newPriority < heap[i].priority) {
                    heap[i].priority = newPriority;
                    siftUp(i);
                }
                return;
            }
        }
        push(newPriority, val);
    }
};
