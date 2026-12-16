/*
    Лабораторная работа 5
    Обобщенное программирование, шаблоны функций и типов, статический полиморфизм

    Какой контейнер проверять, выбирается макросом при сборке:
        g++ -std=c++17 -DVECTOR lab_5_containers.cpp -o lab_5
    Макросы: ARRAY, VECTOR, FORWARD_LIST, LIST, PRIORITY_QUEUE, DEQUE, QUEUE,
             STACK, SET, UNORDERED_MAP, NESTED (рекурсивная инстанциация).
*/

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <string>
#include <type_traits>
#include <utility>

// Если макрос не задан, проверяю свой вариант - очередь с приоритетом.
#if !defined(ARRAY) && !defined(VECTOR) && !defined(FORWARD_LIST) && !defined(LIST) && \
    !defined(PRIORITY_QUEUE) && !defined(DEQUE) && !defined(QUEUE) && !defined(STACK) && \
    !defined(SET) && !defined(UNORDERED_MAP) && !defined(NESTED)
#define PRIORITY_QUEUE
#endif

// ==================== Итератор для array и vector ====================

// Элементы лежат в памяти подряд, поэтому внутри обычный указатель.
// Для std::sort нужен итератор произвольного доступа: +, -, [], <.
template <class T>
class array_iterator {
private:
    T* ptr = nullptr;

public:
    using iterator_category = std::random_access_iterator_tag;
    using value_type = std::remove_cv_t<T>;
    using difference_type = std::ptrdiff_t;
    using pointer = T*;
    using reference = T&;

    array_iterator() = default;
    explicit array_iterator(T* value) : ptr(value) {}

    T& operator*() const {
        return *ptr;
    }

    T* operator->() const {
        return ptr;
    }

    T& operator[](difference_type offset) const {
        return ptr[offset];
    }

    array_iterator& operator++() {
        ++ptr;
        return *this;
    }

    array_iterator operator++(int) {
        array_iterator old = *this;
        ++ptr;
        return old;
    }

    array_iterator& operator--() {
        --ptr;
        return *this;
    }

    array_iterator operator--(int) {
        array_iterator old = *this;
        --ptr;
        return old;
    }

    array_iterator& operator+=(difference_type offset) {
        ptr += offset;
        return *this;
    }

    array_iterator& operator-=(difference_type offset) {
        ptr -= offset;
        return *this;
    }

    friend array_iterator operator+(array_iterator it, difference_type offset) {
        return it += offset;
    }

    friend array_iterator operator+(difference_type offset, array_iterator it) {
        return it += offset;
    }

    friend array_iterator operator-(array_iterator it, difference_type offset) {
        return it -= offset;
    }

    // Расстояние между итераторами.
    friend difference_type operator-(array_iterator a, array_iterator b) {
        return a.ptr - b.ptr;
    }

    friend bool operator==(array_iterator a, array_iterator b) {
        return a.ptr == b.ptr;
    }

    friend bool operator!=(array_iterator a, array_iterator b) {
        return !(a == b);
    }

    friend bool operator<(array_iterator a, array_iterator b) {
        return a.ptr < b.ptr;
    }

    friend bool operator>(array_iterator a, array_iterator b) {
        return b < a;
    }

    friend bool operator<=(array_iterator a, array_iterator b) {
        return !(b < a);
    }

    friend bool operator>=(array_iterator a, array_iterator b) {
        return !(a < b);
    }
};

// ==================== array ====================

// Массив, размер которого задаётся при создании и больше не меняется.
template <class T>
class array {
private:
    T* elements = nullptr;
    size_t length = 0;

public:
    using iterator = array_iterator<T>;
    using const_iterator = array_iterator<const T>;

    array() = default;

    array(std::initializer_list<T> values)
        : elements(new T[values.size()]), length(values.size()) {
        std::copy(values.begin(), values.end(), elements);
    }

    array(const array& other) : elements(new T[other.length]), length(other.length) {
        std::copy(other.begin(), other.end(), elements);
    }

    array(array&& other) noexcept {
        swap(other);
    }

    ~array() {
        delete[] elements;
    }

    array& operator=(array other) noexcept {
        swap(other);
        return *this;
    }

    size_t size() const {
        return length;
    }

    bool empty() const {
        return length == 0;
    }

    T& operator[](size_t index) {
        return elements[index];
    }

    const T& operator[](size_t index) const {
        return elements[index];
    }

    T& front() {
        return elements[0];
    }

    const T& front() const {
        return elements[0];
    }

    T& back() {
        return elements[length - 1];
    }

    const T& back() const {
        return elements[length - 1];
    }

    iterator begin() {
        return iterator(elements);
    }

    iterator end() {
        return iterator(elements + length);
    }

    const_iterator begin() const {
        return const_iterator(elements);
    }

    const_iterator end() const {
        return const_iterator(elements + length);
    }

    void swap(array& other) noexcept {
        std::swap(elements, other.elements);
        std::swap(length, other.length);
    }
};

// ==================== vector ====================

// Вектор из предыдущих работ, ставший шаблоном.
// Новое: итераторы произвольного доступа и удаление по итератору и диапазону.
template <class T>
class vector {
private:
    T* elements = nullptr;
    size_t length = 0;
    size_t capacity = 0;

    // Увеличиваю вместимость вдвое, если место кончилось.
    void grow_if_full() {
        if (length == capacity) {
            reserve(capacity == 0 ? 1 : capacity * 2);
        }
    }

public:
    using iterator = array_iterator<T>;
    using const_iterator = array_iterator<const T>;

    vector() = default;

    vector(std::initializer_list<T> values) : vector() {
        reserve(values.size());
        for (const T& value : values) {
            push_back(value);
        }
    }

    vector(const vector& other) : vector() {
        reserve(other.length);
        for (const T& value : other) {
            push_back(value);
        }
    }

    vector(vector&& other) noexcept {
        swap(other);
    }

    ~vector() {
        delete[] elements;
    }

    vector& operator=(vector other) noexcept {
        swap(other);
        return *this;
    }

    void reserve(size_t count) {
        if (count <= capacity) {
            return;
        }
        T* replacement = new T[count];
        for (size_t index = 0; index < length; ++index) {
            replacement[index] = std::move(elements[index]);
        }
        delete[] elements;
        elements = replacement;
        capacity = count;
    }

    // Принимаю копию: value может быть элементом этого же вектора,
    // а при увеличении вместимости старая память освобождается.
    void push_back(T value) {
        grow_if_full();
        elements[length++] = std::move(value);
    }

    // Удаляю последний элемент; T() освобождает то, чем он владел.
    void pop_back() {
        if (length > 0) {
            elements[--length] = T();
        }
    }

    // Вставляю значение перед position.
    iterator insert(iterator position, T value) {
        // Запоминаю смещение: после увеличения вместимости position недействителен.
        std::ptrdiff_t offset = position - begin();
        grow_if_full();
        ++length;
        iterator place = begin() + offset;
        for (iterator current = end() - 1; current != place; --current) {
            *current = std::move(*(current - 1));
        }
        *place = std::move(value);
        return place;
    }

    // Удаляю один элемент, возвращаю итератор на следующий за ним.
    iterator erase(iterator position) {
        return erase(position, position + 1);
    }

    // Удаляю элементы из диапазона [first, last).
    iterator erase(iterator first, iterator last) {
        std::ptrdiff_t count = last - first;
        if (count == 0) {
            return first;
        }
        iterator place = first;
        for (iterator current = last; current != end(); ++current) {
            *place = std::move(*current);
            ++place;
        }
        for (; count > 0; --count) {
            pop_back();
        }
        return first;
    }

    void clear() {
        while (!empty()) {
            pop_back();
        }
    }

    size_t size() const {
        return length;
    }

    bool empty() const {
        return length == 0;
    }

    T& operator[](size_t index) {
        return elements[index];
    }

    const T& operator[](size_t index) const {
        return elements[index];
    }

    T& front() {
        return elements[0];
    }

    const T& front() const {
        return elements[0];
    }

    T& back() {
        return elements[length - 1];
    }

    const T& back() const {
        return elements[length - 1];
    }

    iterator begin() {
        return iterator(elements);
    }

    iterator end() {
        return iterator(elements + length);
    }

    const_iterator begin() const {
        return const_iterator(elements);
    }

    const_iterator end() const {
        return const_iterator(elements + length);
    }

    void swap(vector& other) noexcept {
        std::swap(elements, other.elements);
        std::swap(length, other.length);
        std::swap(capacity, other.capacity);
    }

    friend bool operator==(const vector& a, const vector& b) {
        return a.length == b.length && std::equal(a.begin(), a.end(), b.begin());
    }

    friend bool operator!=(const vector& a, const vector& b) {
        return !(a == b);
    }
};

// ==================== forward_list ====================

// Односвязный список: каждый узел знает только следующий.
template <class T>
class forward_list {
private:
    struct node {
        T value;
        node* next;
    };

    node* head = nullptr;

    // Value - это T или const T, чтобы не писать два одинаковых итератора.
    template <class Value>
    class basic_iterator {
    private:
        friend class forward_list;
        node* current = nullptr;

        explicit basic_iterator(node* value) : current(value) {}

    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = Value*;
        using reference = Value&;

        basic_iterator() = default;

        Value& operator*() const {
            return current->value;
        }

        Value* operator->() const {
            return &current->value;
        }

        basic_iterator& operator++() {
            current = current->next;
            return *this;
        }

        basic_iterator operator++(int) {
            basic_iterator old = *this;
            ++*this;
            return old;
        }

        friend bool operator==(basic_iterator a, basic_iterator b) {
            return a.current == b.current;
        }

        friend bool operator!=(basic_iterator a, basic_iterator b) {
            return !(a == b);
        }
    };

public:
    using iterator = basic_iterator<T>;
    using const_iterator = basic_iterator<const T>;

    forward_list() = default;

    // Создаю список из элементов диапазона [first, last).
    template <class Iterator>
    forward_list(Iterator first, Iterator last) : forward_list() {
        node** place = &head; // куда записать адрес следующего узла
        for (; first != last; ++first) {
            *place = new node{*first, nullptr};
            place = &(*place)->next;
        }
    }

    forward_list(std::initializer_list<T> values)
        : forward_list(values.begin(), values.end()) {}

    forward_list(const forward_list& other) : forward_list(other.begin(), other.end()) {}

    forward_list(forward_list&& other) noexcept {
        swap(other);
    }

    ~forward_list() {
        clear();
    }

    forward_list& operator=(forward_list other) noexcept {
        swap(other);
        return *this;
    }

    void push_front(const T& value) {
        head = new node{value, head};
    }

    void pop_front() {
        if (empty()) {
            return;
        }
        node* removed = head;
        head = head->next;
        delete removed;
    }

    // Вставляю значение после position.
    iterator insert_after(iterator position, const T& value) {
        node* added = new node{value, position.current->next};
        position.current->next = added;
        return iterator(added);
    }

    // Удаляю элемент, стоящий после position.
    iterator erase_after(iterator position) {
        node* removed = position.current->next;
        if (removed != nullptr) {
            position.current->next = removed->next;
            delete removed;
        }
        return iterator(position.current->next);
    }

    void clear() {
        while (!empty()) {
            pop_front();
        }
    }

    bool empty() const {
        return head == nullptr;
    }

    T& front() {
        return head->value;
    }

    const T& front() const {
        return head->value;
    }

    iterator begin() {
        return iterator(head);
    }

    iterator end() {
        return iterator(nullptr);
    }

    const_iterator begin() const {
        return const_iterator(head);
    }

    const_iterator end() const {
        return const_iterator(nullptr);
    }

    void swap(forward_list& other) noexcept {
        std::swap(head, other.head);
    }
};

// ==================== list ====================

// Двусвязный список, замкнутый в кольцо через служебный узел без значения.
// Служебный узел стоит после последнего элемента (это end()) и перед первым,
// поэтому вставка и удаление в начале, середине и конце одинаковы.
template <class T>
class list {
private:
    struct node_base {
        node_base* prev = this;
        node_base* next = this;
    };

    struct node : node_base {
        T value;
        explicit node(const T& source) : value(source) {}
    };

    node_base* sentinel = new node_base;
    size_t length = 0;

    template <class Value>
    class basic_iterator {
    private:
        friend class list;
        node_base* current = nullptr;

        explicit basic_iterator(node_base* value) : current(value) {}

    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = Value*;
        using reference = Value&;

        basic_iterator() = default;

        Value& operator*() const {
            return static_cast<node*>(current)->value;
        }

        Value* operator->() const {
            return &**this;
        }

        basic_iterator& operator++() {
            current = current->next;
            return *this;
        }

        basic_iterator operator++(int) {
            basic_iterator old = *this;
            ++*this;
            return old;
        }

        basic_iterator& operator--() {
            current = current->prev;
            return *this;
        }

        basic_iterator operator--(int) {
            basic_iterator old = *this;
            --*this;
            return old;
        }

        friend bool operator==(basic_iterator a, basic_iterator b) {
            return a.current == b.current;
        }

        friend bool operator!=(basic_iterator a, basic_iterator b) {
            return !(a == b);
        }
    };

public:
    using iterator = basic_iterator<T>;
    using const_iterator = basic_iterator<const T>;

    list() = default;

    list(std::initializer_list<T> values) : list() {
        for (const T& value : values) {
            push_back(value);
        }
    }

    list(const list& other) : list() {
        for (const T& value : other) {
            push_back(value);
        }
    }

    list(list&& other) : list() {
        swap(other);
    }

    ~list() {
        clear();
        delete sentinel;
    }

    list& operator=(list other) noexcept {
        swap(other);
        return *this;
    }

    // Вставляю значение перед position.
    iterator insert(iterator position, const T& value) {
        node_base* added = new node(value);
        added->next = position.current;
        added->prev = position.current->prev;
        added->prev->next = added;
        added->next->prev = added;
        ++length;
        return iterator(added);
    }

    // Удаляю элемент, возвращаю итератор на следующий за ним.
    iterator erase(iterator position) {
        node_base* removed = position.current;
        node_base* following = removed->next;
        removed->prev->next = following;
        following->prev = removed->prev;
        delete static_cast<node*>(removed);
        --length;
        return iterator(following);
    }

    void push_front(const T& value) {
        insert(begin(), value);
    }

    void push_back(const T& value) {
        insert(end(), value);
    }

    void pop_front() {
        if (!empty()) {
            erase(begin());
        }
    }

    void pop_back() {
        if (!empty()) {
            erase(--end());
        }
    }

    void clear() {
        while (!empty()) {
            pop_front();
        }
    }

    size_t size() const {
        return length;
    }

    bool empty() const {
        return length == 0;
    }

    T& front() {
        return *begin();
    }

    const T& front() const {
        return *begin();
    }

    T& back() {
        return *--end();
    }

    const T& back() const {
        return *--end();
    }

    iterator begin() {
        return iterator(sentinel->next);
    }

    iterator end() {
        return iterator(sentinel);
    }

    const_iterator begin() const {
        return const_iterator(sentinel->next);
    }

    const_iterator end() const {
        return const_iterator(sentinel);
    }

    void swap(list& other) noexcept {
        std::swap(sentinel, other.sentinel);
        std::swap(length, other.length);
    }
};

// ==================== deque ====================

// Двусторонняя очередь на кольцевом буфере: после последней ячейки массива
// идёт нулевая, поэтому добавление с обеих сторон не сдвигает элементы.
template <class T>
class deque {
private:
    T* elements = nullptr;
    size_t capacity = 0;
    size_t first = 0; // ячейка, в которой лежит первый элемент
    size_t length = 0;

    // Перевожу номер элемента в номер ячейки массива.
    size_t position(size_t index) const {
        return (first + index) % capacity;
    }

    void grow_if_full() {
        if (length < capacity) {
            return;
        }
        size_t new_capacity = capacity == 0 ? 1 : capacity * 2;
        T* replacement = new T[new_capacity];
        for (size_t index = 0; index < length; ++index) {
            replacement[index] = std::move(elements[position(index)]);
        }
        delete[] elements;
        elements = replacement;
        capacity = new_capacity;
        first = 0;
    }

public:
    deque() = default;

    deque(std::initializer_list<T> values) : deque() {
        for (const T& value : values) {
            push_back(value);
        }
    }

    deque(const deque& other) : deque() {
        for (size_t index = 0; index < other.length; ++index) {
            push_back(other[index]);
        }
    }

    deque(deque&& other) noexcept {
        swap(other);
    }

    ~deque() {
        delete[] elements;
    }

    deque& operator=(deque other) noexcept {
        swap(other);
        return *this;
    }

    void push_back(T value) {
        grow_if_full();
        elements[position(length)] = std::move(value);
        ++length;
    }

    void push_front(T value) {
        grow_if_full();
        first = position(capacity - 1); // на одну ячейку назад по кольцу
        elements[first] = std::move(value);
        ++length;
    }

    void pop_back() {
        if (!empty()) {
            back() = T();
            --length;
        }
    }

    void pop_front() {
        if (!empty()) {
            front() = T();
            first = position(1);
            --length;
        }
    }

    size_t size() const {
        return length;
    }

    bool empty() const {
        return length == 0;
    }

    T& operator[](size_t index) {
        return elements[position(index)];
    }

    const T& operator[](size_t index) const {
        return elements[position(index)];
    }

    T& front() {
        return (*this)[0];
    }

    const T& front() const {
        return (*this)[0];
    }

    T& back() {
        return (*this)[length - 1];
    }

    const T& back() const {
        return (*this)[length - 1];
    }

    void swap(deque& other) noexcept {
        std::swap(elements, other.elements);
        std::swap(capacity, other.capacity);
        std::swap(first, other.first);
        std::swap(length, other.length);
    }
};

// ==================== queue, stack, priority_queue ====================

// Это адаптеры: данные хранит другой контейнер, а адаптер оставляет
// только нужные операции. Копирование и удаление делает сам контейнер.

// Очередь: первым пришёл - первым ушёл.
template <class T, class Container = deque<T>>
class queue {
private:
    Container elements;

public:
    void push(const T& value) {
        elements.push_back(value);
    }

    void pop() {
        elements.pop_front();
    }

    T& front() {
        return elements.front();
    }

    const T& front() const {
        return elements.front();
    }

    T& back() {
        return elements.back();
    }

    const T& back() const {
        return elements.back();
    }

    size_t size() const {
        return elements.size();
    }

    bool empty() const {
        return elements.empty();
    }
};

// Стек: последним пришёл - первым ушёл.
template <class T, class Container = vector<T>>
class stack {
private:
    Container elements;

public:
    void push(const T& value) {
        elements.push_back(value);
    }

    void pop() {
        elements.pop_back();
    }

    T& top() {
        return elements.back();
    }

    const T& top() const {
        return elements.back();
    }

    size_t size() const {
        return elements.size();
    }

    bool empty() const {
        return elements.empty();
    }
};

// Очередь с приоритетом на двоичной куче. Как и в std, сверху самый большой
// элемент; с Compare = std::greater<T> сверху будет самый маленький.
template <class T, class Compare = std::less<T>>
class priority_queue {
private:
    vector<T> elements;
    Compare less;

    // Поднимаю элемент, пока он больше родителя.
    void sift_up(size_t index) {
        while (index > 0) {
            size_t parent = (index - 1) / 2;
            if (!less(elements[parent], elements[index])) {
                break;
            }
            std::swap(elements[parent], elements[index]);
            index = parent;
        }
    }

    // Опускаю элемент, пока он меньше кого-то из детей.
    void sift_down(size_t index) {
        while (true) {
            size_t left = 2 * index + 1;
            size_t right = 2 * index + 2;
            size_t largest = index;
            if (left < size() && less(elements[largest], elements[left])) {
                largest = left;
            }
            if (right < size() && less(elements[largest], elements[right])) {
                largest = right;
            }
            if (largest == index) {
                break;
            }
            std::swap(elements[index], elements[largest]);
            index = largest;
        }
    }

public:
    priority_queue() = default;

    priority_queue(std::initializer_list<T> values) {
        for (const T& value : values) {
            push(value);
        }
    }

    void push(const T& value) {
        elements.push_back(value);
        sift_up(size() - 1);
    }

    // Ставлю последний элемент на место верхнего и опускаю его.
    void pop() {
        if (empty()) {
            return;
        }
        std::swap(elements.front(), elements.back());
        elements.pop_back();
        sift_down(0);
    }

    // Только чтение: изменение верхнего элемента сломало бы кучу.
    const T& top() const {
        return elements.front();
    }

    size_t size() const {
        return elements.size();
    }

    bool empty() const {
        return elements.empty();
    }
};

// ==================== set ====================

// Множество на двоичном дереве поиска: слева от узла меньшие значения,
// справа большие. Дерево не балансируется, поэтому операции занимают
// O(log n) в среднем и O(n), если добавлять уже упорядоченные данные.
template <class T>
class set {
private:
    struct node {
        T value;
        node* parent;
        node* left = nullptr;
        node* right = nullptr;

        node(const T& source, node* owner) : value(source), parent(owner) {}
    };

    node* root = nullptr;
    size_t length = 0;

    // Самый маленький узел поддерева.
    static node* leftmost(node* current) {
        while (current != nullptr && current->left != nullptr) {
            current = current->left;
        }
        return current;
    }

    // Следующий по возрастанию узел.
    static node* next(node* current) {
        if (current->right != nullptr) {
            return leftmost(current->right);
        }
        // Поднимаюсь, пока не приду к родителю из левой ветки.
        while (current->parent != nullptr && current == current->parent->right) {
            current = current->parent;
        }
        return current->parent;
    }

    // Ставлю поддерево replacement на место узла target.
    void replace(node* target, node* replacement) {
        if (target->parent == nullptr) {
            root = replacement;
        } else if (target == target->parent->left) {
            target->parent->left = replacement;
        } else {
            target->parent->right = replacement;
        }
        if (replacement != nullptr) {
            replacement->parent = target->parent;
        }
    }

public:
    // Элементы множества менять нельзя: нарушился бы порядок в дереве.
    class iterator {
    private:
        friend class set;
        node* current = nullptr;

        explicit iterator(node* value) : current(value) {}

    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = const T*;
        using reference = const T&;

        iterator() = default;

        const T& operator*() const {
            return current->value;
        }

        const T* operator->() const {
            return &current->value;
        }

        iterator& operator++() {
            current = next(current);
            return *this;
        }

        iterator operator++(int) {
            iterator old = *this;
            ++*this;
            return old;
        }

        friend bool operator==(iterator a, iterator b) {
            return a.current == b.current;
        }

        friend bool operator!=(iterator a, iterator b) {
            return !(a == b);
        }
    };

    set() = default;

    set(std::initializer_list<T> values) : set() {
        for (const T& value : values) {
            insert(value);
        }
    }

    // Добавляю родителей раньше детей, чтобы копия имела ту же форму дерева.
    set(const set& other) : set() {
        vector<node*> waiting;
        if (other.root != nullptr) {
            waiting.push_back(other.root);
        }
        while (!waiting.empty()) {
            node* source = waiting.back();
            waiting.pop_back();
            insert(source->value);
            if (source->left != nullptr) {
                waiting.push_back(source->left);
            }
            if (source->right != nullptr) {
                waiting.push_back(source->right);
            }
        }
    }

    set(set&& other) noexcept {
        swap(other);
    }

    ~set() {
        clear();
    }

    set& operator=(set other) noexcept {
        swap(other);
        return *this;
    }

    // Возвращаю итератор на элемент и true, если он добавлен только сейчас.
    std::pair<iterator, bool> insert(const T& value) {
        node* parent = nullptr;
        node** place = &root; // куда записать адрес нового узла
        while (*place != nullptr) {
            parent = *place;
            if (value < parent->value) {
                place = &parent->left;
            } else if (parent->value < value) {
                place = &parent->right;
            } else {
                return {iterator(parent), false};
            }
        }
        *place = new node(value, parent);
        ++length;
        return {iterator(*place), true};
    }

    iterator find(const T& value) const {
        node* current = root;
        while (current != nullptr) {
            if (value < current->value) {
                current = current->left;
            } else if (current->value < value) {
                current = current->right;
            } else {
                break;
            }
        }
        return iterator(current);
    }

    // Во множестве значение встречается 0 или 1 раз.
    size_t count(const T& value) const {
        return find(value) == end() ? 0 : 1;
    }

    // Удаляю элемент по итератору, возвращаю итератор на следующий.
    iterator erase(iterator position) {
        node* target = position.current;
        node* following = next(target);
        if (target->left == nullptr) {
            replace(target, target->right);
        } else if (target->right == nullptr) {
            replace(target, target->left);
        } else {
            // Есть оба ребёнка: место узла занимает следующий по возрастанию,
            // он лежит в правом поддереве и не имеет левого ребёнка.
            if (following->parent != target) {
                replace(following, following->right);
                following->right = target->right;
                following->right->parent = following;
            }
            replace(target, following);
            following->left = target->left;
            following->left->parent = following;
        }
        delete target;
        --length;
        return iterator(following);
    }

    // Удаляю элемент по значению, возвращаю количество удалённых.
    size_t erase(const T& value) {
        iterator position = find(value);
        if (position == end()) {
            return 0;
        }
        erase(position);
        return 1;
    }

    // Спускаюсь до листа, удаляю его и возвращаюсь к родителю.
    void clear() {
        node* current = root;
        while (current != nullptr) {
            if (current->left != nullptr) {
                current = current->left;
            } else if (current->right != nullptr) {
                current = current->right;
            } else {
                node* parent = current->parent;
                replace(current, nullptr);
                delete current;
                current = parent;
            }
        }
        length = 0;
    }

    size_t size() const {
        return length;
    }

    bool empty() const {
        return length == 0;
    }

    iterator begin() const {
        return iterator(leftmost(root));
    }

    iterator end() const {
        return iterator(nullptr);
    }

    void swap(set& other) noexcept {
        std::swap(root, other.root);
        std::swap(length, other.length);
    }
};

// ==================== unordered_map ====================

// Хеш-таблица. Сами пары лежат в списке, а корзины хранят итераторы на них.
// Номер корзины - остаток от деления хеша ключа на количество корзин.
template <class Key, class Value, class Hash = std::hash<Key>>
class unordered_map {
public:
    using value_type = std::pair<const Key, Value>;
    using iterator = typename list<value_type>::iterator;
    using const_iterator = typename list<value_type>::const_iterator;

private:
    list<value_type> elements;
    vector<vector<iterator>> buckets;

    size_t bucket_index(const Key& key) const {
        return Hash()(key) % buckets.size();
    }

    // Создаю count корзин и заново раскладываю по ним все элементы.
    void rehash(size_t count) {
        vector<vector<iterator>> replacement;
        replacement.reserve(count);
        while (replacement.size() < count) {
            replacement.push_back(vector<iterator>());
        }
        buckets.swap(replacement);
        for (iterator it = begin(); it != end(); ++it) {
            buckets[bucket_index(it->first)].push_back(it);
        }
    }

public:
    unordered_map() = default;

    unordered_map(std::initializer_list<value_type> values) {
        for (const value_type& value : values) {
            insert(value);
        }
    }

    // Корзины копировать нельзя: их итераторы указывают на чужой список.
    unordered_map(const unordered_map& other) : elements(other.elements) {
        rehash(other.buckets.size());
    }

    unordered_map(unordered_map&& other) {
        swap(other);
    }

    unordered_map& operator=(unordered_map other) noexcept {
        swap(other);
        return *this;
    }

    iterator find(const Key& key) {
        if (!buckets.empty()) {
            for (iterator it : buckets[bucket_index(key)]) {
                if (it->first == key) {
                    return it;
                }
            }
        }
        return end();
    }

    size_t count(const Key& key) const {
        if (!buckets.empty()) {
            for (iterator it : buckets[bucket_index(key)]) {
                if (it->first == key) {
                    return 1;
                }
            }
        }
        return 0;
    }

    // Добавляю пару, если такого ключа ещё нет.
    std::pair<iterator, bool> insert(const value_type& value) {
        iterator found = find(value.first);
        if (found != end()) {
            return {found, false};
        }
        // Держу в среднем не больше одного элемента на корзину.
        if (size() == buckets.size()) {
            rehash(buckets.empty() ? 8 : buckets.size() * 2);
        }
        iterator added = elements.insert(end(), value);
        buckets[bucket_index(value.first)].push_back(added);
        return {added, true};
    }

    // Возвращаю значение по ключу; если ключа нет, добавляю его.
    Value& operator[](const Key& key) {
        iterator found = find(key);
        if (found == end()) {
            found = insert(value_type(key, Value())).first;
        }
        return found->second;
    }

    // Удаляю пару по ключу, возвращаю количество удалённых.
    size_t erase(const Key& key) {
        iterator found = find(key);
        if (found == end()) {
            return 0;
        }
        vector<iterator>& bucket = buckets[bucket_index(key)];
        bucket.erase(std::find(bucket.begin(), bucket.end(), found));
        elements.erase(found);
        return 1;
    }

    void clear() {
        elements.clear();
        buckets.clear();
    }

    size_t size() const {
        return elements.size();
    }

    bool empty() const {
        return elements.empty();
    }

    iterator begin() {
        return elements.begin();
    }

    iterator end() {
        return elements.end();
    }

    const_iterator begin() const {
        return elements.begin();
    }

    const_iterator end() const {
        return elements.end();
    }

    void swap(unordered_map& other) noexcept {
        elements.swap(other.elements);
        buckets.swap(other.buckets);
    }
};

// ==================== код для проверки из задания ====================

#ifdef ARRAY
int main()
{
    array<int> a1 = {3, 2, 1};
    array<int> a2 = a1;

    std::sort(a1.begin(), a1.end());

    for (auto n : a1)
        std::cout << n << " ";

    std::reverse_copy(a2.begin(), a2.end(),
                      std::ostream_iterator<int>(std::cout, " "));
}
#endif

#ifdef VECTOR
int main()
{
    vector<int> v{0, 1, 2, 3, 4, 5, 6, 7};

    v.push_back(8);
    v.push_back(9);

    for (int n : v)
        std::cout << n << " ";
    std::cout << "\n";

    v.pop_back();

    v.erase(v.begin());

    v.insert(v.end(), 10);

    v.erase(v.begin() + v.size() - 1, v.end());

    for (auto it = v.begin(); it != v.end();)
    {
        if (*it % 2)
            it = v.erase(it);
        else
            ++it;
    }

    for (int n : v)
        std::cout << n << " ";
}
#endif

#ifdef FORWARD_LIST
int main(int argc, char const *argv[])
{
    forward_list<int> fl1{1, 2, 3, 4, 5};
    forward_list<int> fl2(fl1.begin(), fl1.end());

    for (; !fl1.empty(); fl1.pop_front())
    {
        std::cout << fl1.front() << " ";
    }

    assert(fl1.empty());

    auto itbegin = fl2.begin();
    fl2.insert_after(itbegin, 0);
    fl2.pop_front();
    assert(0 == fl2.front());
}
#endif

#ifdef LIST
int main(int argc, char const *argv[])
{
    list<int> l = {2, 4, 6, 8};

    l.push_front(1);
    l.push_back(9);

    auto it = std::find(l.begin(), l.end(), 6);
    if (it != l.end())
        l.insert(it, 5);

    for (int n : l)
        std::cout << n << " ";
}
#endif

#ifdef PRIORITY_QUEUE
int main()
{
    priority_queue<int> pq1;
    pq1.push(5);
    assert(1 == pq1.size());

    priority_queue<int> pq2{pq1};
    assert(pq1.size() == pq2.size());

    priority_queue<int> pq3({3, 1, 4, 1, 5});
    assert(5 == pq3.size());

    for (; !pq3.empty(); pq3.pop())
        std::cout << pq3.top() << " ";
}
#endif

#ifdef DEQUE
int main(int argc, char const *argv[])
{
    deque<int> q;
    q.push_back(1);
    q.push_back(2);
    q.push_back(3);
    for (; q.size(); q.pop_front())
        std::cout << q.front() << " ";

    deque<int> s;
    s.push_front(1);
    s.push_front(2);
    s.push_front(3);
    for (; s.size(); s.pop_back())
        std::cout << s.back() << " ";
}
#endif

#ifdef QUEUE
int main()
{
    queue<int> q;
    q.push(1);
    q.push(2);
    q.push(3);
    for (; q.size(); q.pop())
        std::cout << q.front() << " ";
}
#endif

#ifdef STACK
int main()
{
    stack<int> s;
    s.push(1);
    s.push(2);
    s.push(3);
    for (; s.size(); s.pop())
        std::cout << s.top() << " ";
}
#endif

#ifdef SET
int main(int argc, char const *argv[])
{
    set<int> s1;

    s1.insert(3);
    s1.insert(3);
    assert(1 == s1.count(3));

    set<int> s2 = {1, 2, 3, 4, 1, 2, 3, 4};
    assert(4 == s2.size());

    for (auto it = s2.begin(); it != s2.end();)
    {
        if (*it % 2)
            it = s2.erase(it);
        else
            ++it;
    }
    assert(0 == s2.erase(1));
}
#endif

#ifdef UNORDERED_MAP
int main(int argc, char const *argv[])
{
    unordered_map<std::string, std::string> u = {
        {"RED", "#FF0000"},
        {"GREEN", "#00FF00"},
        {"BLUE", "#0000FF"}};

    for (auto n : u)
        std::cout << n.first << ": " << n.second << " ";
    std::cout << std::endl;

    u["BLACK"] = "#000000";
    u["WHITE"] = "#FFFFFF";

    for (auto n : u)
        std::cout << n.first << ": " << n.second << " ";
}
#endif

// Проверяю рекурсивную инстанциацию: контейнер внутри контейнера.
#ifdef NESTED
int main()
{
    vector<vector<int>> table{{1, 2, 3}, {4, 5}, {}};
    vector<vector<int>> copy = table;
    assert(copy == table);

    // Копия независима от оригинала.
    copy[2].push_back(6);
    assert(copy != table);
    assert(table[2].empty());

    // Элемент вектора можно добавить в этот же вектор.
    copy.push_back(copy[0]);
    copy.erase(copy.begin());
    assert(3 == copy.size());

    for (const vector<int>& row : copy)
    {
        for (int n : row)
            std::cout << n << " ";
        std::cout << "\n";
    }

    list<list<int>> lists{{1, 2}, {3}};
    assert(3 == lists.back().front());

    unordered_map<std::string, vector<int>> marks;
    marks["math"].push_back(5);
    marks["math"].push_back(4);
    assert(2 == marks["math"].size());
}
#endif
