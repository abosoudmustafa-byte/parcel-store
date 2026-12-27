#pragma once

template <class T>
struct Node {
    T data;
    Node* next;
};

template <class T>
class LinkedList {
    Node<T>* head = nullptr;
    Node<T>* tail = nullptr;
public:
    LinkedList() = default;
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;
    ~LinkedList() { clear(); }

    Node<T>* first() const { return head; }
    bool empty() const { return head == nullptr; }

    void add(const T& value) {
        Node<T>* node = new Node<T>{value, nullptr};
        if (!head) head = tail = node;
        else {
            tail->next = node;
            tail = node;
        }
    }

    void remove(Node<T>* target) {
        Node<T>* prev = nullptr;
        for (Node<T>* cur = head; cur; prev = cur, cur = cur->next) {
            if (cur != target) continue;
            if (prev) prev->next = cur->next;
            else head = cur->next;
            if (cur == tail) tail = prev;
            delete cur;
            return;
        }
    }

    void clear() {
        while (head) remove(head);
    }
};

template <class T>
class Stack {
    Node<T>* topNode = nullptr;
public:
    ~Stack() { clear(); }
    bool empty() const { return !topNode; }
    void push(const T& value) { topNode = new Node<T>{value, topNode}; }
    T pop() {
        Node<T>* node = topNode;
        T value = node->data;
        topNode = node->next;
        delete node;
        return value;
    }
    void clear() {
        while (!empty()) pop();
    }
};

template <class T>
class Queue {
    Node<T>* head = nullptr;
    Node<T>* tail = nullptr;
    int count = 0;
public:
    ~Queue() {
        while (!empty()) dequeue();
    }
    bool empty() const { return !head; }
    int size() const { return count; }
    T front() const { return head->data; }
    void enqueue(const T& value) {
        Node<T>* node = new Node<T>{value, nullptr};
        if (!head) head = tail = node;
        else {
            tail->next = node;
            tail = node;
        }
        count++;
    }
    void dequeue() {
        Node<T>* node = head;
        head = head->next;
        if (!head) tail = nullptr;
        delete node;
        count--;
    }
};

template <class T>
class DynArray {
    T* items = new T[8];
    int count = 0;
    int capacity = 8;
public:
    DynArray() = default;
    DynArray(const DynArray&) = delete;
    DynArray& operator=(const DynArray&) = delete;
    ~DynArray() { delete[] items; }

    int size() const { return count; }
    void clear() { count = 0; }
    T& operator[](int i) { return items[i]; }

    void push(const T& value) {
        if (count == capacity) {
            capacity *= 2;
            T* bigger = new T[capacity];
            for (int i = 0; i < count; i++) bigger[i] = items[i];
            delete[] items;
            items = bigger;
        }
        items[count++] = value;
    }
};

template <class T, class Less>
void mergeSort(DynArray<T>& a, int left, int right, Less less) {
    if (left >= right) return;
    int mid = (left + right) / 2;
    mergeSort(a, left, mid, less);
    mergeSort(a, mid + 1, right, less);
    T* temp = new T[right - left + 1];
    int i = left, j = mid + 1, k = 0;
    while (i <= mid && j <= right) temp[k++] = less(a[j], a[i]) ? a[j++] : a[i++];
    while (i <= mid) temp[k++] = a[i++];
    while (j <= right) temp[k++] = a[j++];
    for (int x = 0; x < k; x++) a[left + x] = temp[x];
    delete[] temp;
}
