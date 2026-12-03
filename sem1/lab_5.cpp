/*
    Лабораторная работа 5
    Обобщенное программирование, шаблоны функций и типов, статический полиморфизм
*/

#include <cassert>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <string>
#include <utility>

// Я храню элементы в динамическом массиве.
template <class T>
class container {
private:
    T* elements = nullptr;
    size_t length = 0;
    size_t capacity = 0;

    void reserve(size_t new_capacity) {
        if (new_capacity <= capacity) {
            return;
        }
        T* replacement = new T[new_capacity];
        for (size_t index = 0; index < length; ++index) {
            replacement[index] = std::move(elements[index]);
        }
        delete[] elements;
        elements = replacement;
        capacity = new_capacity;
    }

public:
    class iterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

        T* ptr = nullptr;

        T& operator*() const {
            return *ptr;
        }

        T* operator->() const {
            return ptr;
        }

        iterator& operator++() {
            ++ptr;
            return *this;
        }

        iterator operator++(int) {
            iterator old = *this;
            ++ptr;
            return old;
        }

        iterator& operator--() {
            --ptr;
            return *this;
        }

        iterator operator--(int) {
            iterator old = *this;
            --ptr;
            return old;
        }

        friend bool operator==(iterator a, iterator b) {
            return a.ptr == b.ptr;
        }

        friend bool operator!=(iterator a, iterator b) {
            return !(a == b);
        }
    };

    class reverse_iterator {
    private:
        iterator current;

    public:
        explicit reverse_iterator(iterator value) : current(value) {}

        iterator base() const {
            return current;
        }

        T& operator*() const {
            iterator previous = current;
            --previous;
            return *previous;
        }

        reverse_iterator& operator++() {
            --current;
            return *this;
        }

        reverse_iterator operator++(int) {
            reverse_iterator old(*this);
            ++*this;
            return old;
        }

        reverse_iterator& operator--() {
            ++current;
            return *this;
        }

        friend bool operator==(reverse_iterator a, reverse_iterator b) {
            return a.current == b.current;
        }

        friend bool operator!=(reverse_iterator a, reverse_iterator b) {
            return !(a == b);
        }

        friend bool operator==(reverse_iterator reverse, iterator forward) {
            return reverse.current.ptr - 1 == forward.ptr;
        }
    };

    container() = default;

    // Я создаю контейнер из списка значений.
    container(std::initializer_list<T> values) {
        for (const T& value : values) {
            push(value);
        }
    }

    // Я создаю контейнер из массива, заканчивающегося значением T{}.
    container(const T* values) {
        while (*values != T{}) {
            push(*values);
            ++values;
        }
        push(T{});
    }

    container(const container& other) {
        for (size_t index = 0; index < other.length; ++index) {
            push(other.elements[index]);
        }
    }

    container(container&& other) noexcept
        : elements(other.elements), length(other.length), capacity(other.capacity) {
        other.elements = nullptr;
        other.length = 0;
        other.capacity = 0;
    }

    ~container() {
        delete[] elements;
    }

    container& operator=(container other) noexcept {
        swap(other);
        return *this;
    }

    // Я добавляю значение в конец.
    void push(const T& value) {
        if (length == capacity) {
            reserve(capacity == 0 ? 1 : capacity * 2);
        }
        elements[length++] = value;
    }

    // Я возвращаю количество элементов.
    size_t size() const {
        return length;
    }

    // Я возвращаю первый элемент.
    T& front() {
        return elements[0];
    }

    const T& front() const {
        return elements[0];
    }

    // Я возвращаю последний элемент.
    T& back() {
        return elements[length - 1];
    }

    const T& back() const {
        return elements[length - 1];
    }

    // Я даю доступ к элементу по индексу.
    T& operator[](size_t index) {
        return elements[index];
    }

    const T& operator[](size_t index) const {
        return elements[index];
    }

    iterator begin() {
        return iterator{elements};
    }

    iterator end() {
        return iterator{elements + length};
    }

    iterator begin() const {
        return iterator{elements};
    }

    iterator end() const {
        return iterator{elements + length};
    }

    reverse_iterator rbegin() {
        return reverse_iterator(end());
    }

    reverse_iterator rend() {
        return reverse_iterator(begin());
    }

    // Я вставляю значение перед указанной позицией.
    iterator insert(iterator position, const T& value) {
        size_t index = static_cast<size_t>(position.ptr - elements);
        if (length == capacity) {
            reserve(capacity == 0 ? 1 : capacity * 2);
        }
        for (size_t current = length; current > index; --current) {
            elements[current] = std::move(elements[current - 1]);
        }
        elements[index] = value;
        ++length;
        return iterator{elements + index};
    }

    // Я удаляю элемент, на который указывает обратный итератор.
    iterator erase(reverse_iterator position) {
        T* target = position.base().ptr - 1;
        size_t index = static_cast<size_t>(target - elements);
        for (size_t current = index; current + 1 < length; ++current) {
            elements[current] = std::move(elements[current + 1]);
        }
        --length;
        return iterator{elements + index};
    }

    // Я нахожу первое совпадение.
    iterator find(const T& value) {
        for (iterator current = begin(); current != end(); ++current) {
            if (*current == value) {
                return current;
            }
        }
        return end();
    }

    // Я добавляю все элементы другого контейнера.
    void extend(const container& other) {
        for (const T& value : other) {
            push(value);
        }
    }

    void swap(container& other) noexcept {
        std::swap(elements, other.elements);
        std::swap(length, other.length);
        std::swap(capacity, other.capacity);
    }
};

int main() {
    container<int> a({2, 3, 5, 7});
    a.push(11);
    assert(11 == a[a.size() - 1]);
    a.insert(a.begin(), 1);
    assert(1 == a[0]);
    a.extend(container<int>({13, 17, 19}));
    a.erase(a.rbegin());
    assert(a.find(19) == a.end());
    assert(8 == a.size());

    container<char> b = "abra";
    assert(0 == b.back());
    b.erase(b.rbegin());
    b.push('c');
    assert('c' == *b.rbegin());
    b.insert(b.end(), 'a');
    assert('a' == *b.rbegin());
    b.extend(container<char>("dabra"));
    assert(b.rbegin() == b.find(0));
    b[0] = 'A';
    assert('A' == b.front());

    container<std::string> c({"Hello", "world"});
    c[0].append(",");
    c.insert(c.find("world"), " ");
    c[c.size() - 1].append("!");
}
