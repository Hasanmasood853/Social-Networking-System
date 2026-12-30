#pragma once
#include <stdexcept>
#include <limits>

template <typename T>
class MyVector {
private:
    T* data;
    int sz;
    int cap;

    void resize(int newCap) {
        T* newData = new T[newCap];
        try {
            for (int i = 0; i < sz; i++) newData[i] = data[i];
        } catch (...) {
            delete[] newData;
            throw;
        }
        delete[] data;
        data = newData;
        cap = newCap;
    }

public:
    MyVector() : data(new T[2]), sz(0), cap(2) {}

    // Copies own their storage.
    MyVector(const MyVector& other) : data(new T[other.cap]), sz(other.sz), cap(other.cap) {
        try {
            for (int i = 0; i < sz; i++) data[i] = other.data[i];
        } catch (...) {
            delete[] data;
            throw;
        }
    }

    MyVector& operator=(const MyVector& other) {
        if (this == &other) return *this;
        MyVector copy(other);
        swap(copy);
        return *this;
    }

    void swap(MyVector& other) noexcept {
        T* d = data;
        data = other.data;
        other.data = d;
        int n = sz;
        sz = other.sz;
        other.sz = n;
        n = cap;
        cap = other.cap;
        other.cap = n;
    }

    ~MyVector() { delete[] data; }

    void push_back(const T& val) {
        if (sz == cap) {
            if (cap > std::numeric_limits<int>::max()/2) throw std::length_error("Vector capacity exhausted");
            T copy(val); // Keep aliased values valid while resizing.
            resize(cap * 2);
            data[sz] = copy;
        } else data[sz] = val;
        ++sz;
    }

    void pop_back() {
        if (sz > 0) sz--;
    }

    void removeAt(int idx) {
        if (idx < 0 || idx >= sz) return;
        for (int i = idx; i < sz - 1; i++)
            data[i] = data[i + 1];
        sz--;
    }

    T& operator[](int i) { return at(i); }
    const T& operator[](int i) const { return at(i); }

    T& at(int i) {
        if (i < 0 || i >= sz) throw std::out_of_range("MyVector: index out of range");
        return data[i];
    }

    const T& at(int i) const {
        if (i < 0 || i >= sz) throw std::out_of_range("MyVector: index out of range");
        return data[i];
    }

    int size() const { return sz; }
    bool empty() const { return sz == 0; }
    void clear() { sz = 0; }

    bool contains(const T& val) const {
        for (int i = 0; i < sz; i++)
            if (data[i] == val) return true;
        return false;
    }

    void remove(const T& val) {
        int idx = -1;
        for (int i = 0; i < sz; i++) {
            if (data[i] == val) { idx = i; break; }
        }
        removeAt(idx);
    }

    T* begin() { return data; }
    T* end()   { return data + sz; }
    const T* begin() const { return data; }
    const T* end()   const { return data + sz; }
};
