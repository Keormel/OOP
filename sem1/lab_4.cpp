#include <algorithm>
#include <cassert>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <utility>

class Vector {
private:
    int* elements = nullptr;
    size_t length = 0;
    size_t capacity = 0;

public:
    Vector() = default;

    // Создаю вектор из списка чисел.
    Vector(std::initializer_list<int> values) {
        for (int value : values) {
            push_back(value);
        }
    }

    // Копирую элементы другого вектора.
    Vector(const Vector& other) {
        for (size_t index = 0; index < other.length; ++index) {
            push_back(other.elements[index]);
        }
    }

    Vector(Vector&& other) noexcept {
        swap(other);
    }

    ~Vector() {
        delete[] elements;
    }

    Vector& operator=(Vector other) noexcept {
        swap(other);
        return *this;
    }

    // Добавляю элемент в конец.
    void push_back(int value) {
        if (length == capacity) {
            size_t new_capacity = capacity == 0 ? 1 : capacity * 2;
            int* replacement = new int[new_capacity];
            for (size_t index = 0; index < length; ++index) {
                replacement[index] = elements[index];
            }
            delete[] elements;
            elements = replacement;
            capacity = new_capacity;
        }
        elements[length++] = value;
    }

    void pop_back() {
        if (length > 0) {
            --length;
        }
    }

    void clear() {
        length = 0;
    }

    size_t size() const {
        return length;
    }

    bool empty() const {
        return length == 0;
    }

    int& operator[](size_t index) {
        return elements[index];
    }

    const int& operator[](size_t index) const {
        return elements[index];
    }

    int& back() {
        return elements[length - 1];
    }

    int* data() {
        return elements;
    }

    void swap(Vector& other) noexcept {
        std::swap(elements, other.elements);
        std::swap(length, other.length);
        std::swap(capacity, other.capacity);
    }

    // Сравниваю элементы по порядку.
    bool operator==(const Vector& other) const {
        if (length != other.length) {
            return false;
        }
        for (size_t index = 0; index < length; ++index) {
            if (elements[index] != other.elements[index]) {
                return false;
            }
        }
        return true;
    }

    bool operator!=(const Vector& other) const {
        return !(*this == other);
    }
};

namespace lab4 {

class iterator {
private:
    int* ptr = nullptr;

public:
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = int;
    using difference_type = std::ptrdiff_t;
    using pointer = int*;
    using reference = int&;

    iterator() = default;
    explicit iterator(int* value) : ptr(value) {}

    // Получаю элемент, на который указывает итератор.
    int& operator*() const {
        return *ptr;
    }

    int* operator->() const {
        return ptr;
    }

    iterator& operator++() {
        ++ptr;
        return *this;
    }

    iterator operator++(int) {
        iterator old(*this);
        ++*this;
        return old;
    }

    iterator& operator--() {
        --ptr;
        return *this;
    }

    iterator operator--(int) {
        iterator old(*this);
        --*this;
        return old;
    }

    friend bool operator==(iterator a, iterator b) {
        return a.ptr == b.ptr;
    }

    friend bool operator!=(iterator a, iterator b) {
        return !(a == b);
    }
};

using reverse_iterator = std::reverse_iterator<iterator>;

class PriorityQueue : public Vector {
private:
    void sift_up(size_t index) {
        while (index > 0) {
            size_t parent = (index - 1) / 2;
            if ((*this)[parent] <= (*this)[index]) {
                break;
            }
            std::swap((*this)[parent], (*this)[index]);
            index = parent;
        }
    }

    void sift_down(size_t index) {
        while (true) {
            size_t left = 2 * index + 1;
            size_t right = 2 * index + 2;
            size_t smallest = index;
            if (left < size() && (*this)[left] < (*this)[smallest]) {
                smallest = left;
            }
            if (right < size() && (*this)[right] < (*this)[smallest]) {
                smallest = right;
            }
            if (smallest == index) {
                break;
            }
            std::swap((*this)[index], (*this)[smallest]);
            index = smallest;
        }
    }

public:
    using reverse_iterator = lab4::reverse_iterator;

    PriorityQueue() = default;

    explicit PriorityQueue(Vector values) : Vector(std::move(values)) {
        for (size_t index = size() / 2; index > 0; --index) {
            sift_down(index - 1);
        }
    }

    PriorityQueue(iterator first, iterator last) {
        assign(first, last);
    }

    PriorityQueue(reverse_iterator first, reverse_iterator last) {
        assign(first, last);
    }

    void push(int value) {
        push_back(value);
        sift_up(size() - 1);
    }

    int top() const {
        return empty() ? 0 : (*this)[0];
    }

    void pop() {
        if (empty()) {
            return;
        }
        (*this)[0] = back();
        pop_back();
        if (!empty()) {
            sift_down(0);
        }
    }

    iterator begin() {
        return iterator(data());
    }

    iterator end() {
        return iterator(data() + size());
    }

    reverse_iterator rbegin() {
        return reverse_iterator(end());
    }

    reverse_iterator rend() {
        return reverse_iterator(begin());
    }

    // Заполняю очередь элементами из диапазона.
    template <class Iterator>
    void assign(Iterator first, Iterator last) {
        Vector values;
        for (; first != last; ++first) {
            values.push_back(*first);
        }
        Vector::operator=(std::move(values));
        for (size_t index = size() / 2; index > 0; --index) {
            sift_down(index - 1);
        }
    }
};

}

int main() {
    Vector values{19, 47, 74, 91};
    lab4::PriorityQueue a(values);
    for (auto it = a.begin(); it != a.end(); ++it) {
        std::cout << *it << " ";
    }

    lab4::PriorityQueue b(a.begin(), a.end());
    assert(a == b);
    for (int value : b) {
        std::cout << value << " ";
    }

    lab4::PriorityQueue c(b.begin(), b.end());
    assert(std::equal(c.begin(), c.end(), b.begin()));
    for (auto it = c.rbegin(); it != c.rend(); ++it) {
        std::cout << *it << " ";
    }

    lab4::PriorityQueue d(c.rbegin(), c.rend());
    for (int value : d) {
        std::cout << value << " ";
    }
}
