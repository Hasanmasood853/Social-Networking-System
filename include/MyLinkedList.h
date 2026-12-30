#pragma once

template <typename T>
class MyLinkedList {
public:
    struct Node {
        T data;
        Node* next;
        Node(const T& d) : data(d), next(nullptr) {}
    };

private:
    // Keeping a tail makes append O(1).
    Node* head;
    Node* tail;
    int sz;

public:
    MyLinkedList() : head(nullptr), tail(nullptr), sz(0) {}

    MyLinkedList(const MyLinkedList& other) : head(nullptr), tail(nullptr), sz(0) {
        Node* cur = other.head;
        try { while (cur) { push_back(cur->data); cur = cur->next; } }
        catch (...) { clear(); throw; }
    }

    MyLinkedList& operator=(const MyLinkedList& other) {
        if (this == &other) return *this;
        MyLinkedList copy(other);
        Node* h = head; head = copy.head; copy.head = h;
        Node* t = tail; tail = copy.tail; copy.tail = t;
        int n = sz; sz = copy.sz; copy.sz = n;
        return *this;
    }

    ~MyLinkedList() { clear(); }

    void push_front(const T& val) {
        Node* n = new Node(val);
        n->next = head;
        head = n;
        if (!tail) tail = head;
        sz++;
    }

    void push_back(const T& val) {
        Node* n = new Node(val);
        if (!tail) { head = tail = n; }
        else { tail->next = n; tail = n; }
        sz++;
    }

    void pop_front() {
        if (!head) return;
        Node* tmp = head;
        head = head->next;
        if (!head) tail = nullptr;
        delete tmp;
        sz--;
    }

    bool remove(const T& val) {
        Node* prev = nullptr;
        Node* cur = head;
        while (cur) {
            if (cur->data == val) {
                if (prev) prev->next = cur->next;
                else head = cur->next;
                if (cur == tail) tail = prev;
                delete cur;
                sz--;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    Node* getHead() const { return head; }
    int size() const { return sz; }
    bool empty() const { return sz == 0; }

    void clear() {
        while (head) {
            Node* tmp = head;
            head = head->next;
            delete tmp;
        }
        tail = nullptr;
        sz = 0;
    }

    bool contains(const T& val) const {
        Node* cur = head;
        while (cur) {
            if (cur->data == val) return true;
            cur = cur->next;
        }
        return false;
    }
};
