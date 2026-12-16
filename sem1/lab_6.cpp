/*
    Лабораторная работа 6
    Наследование
    Обобщенное программирование, интерфейсы, динамический полиморфизм
*/

#include <cassert>
#include <cstddef>
#include <initializer_list>
#include <utility>

// Вектор из лабораторной работы 4.
class Vector {
private:
    int* elements = nullptr;
    size_t length = 0;
    size_t capacity = 0;

public:
    Vector() = default;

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

    void swap(Vector& other) noexcept {
        std::swap(elements, other.elements);
        std::swap(length, other.length);
        std::swap(capacity, other.capacity);
    }
};

namespace lab6 {

// Интерфейс контейнера: все операции чисто виртуальные, их реализует наследник.
// Через указатель abstract_data_t* можно работать с любым наследником,
// нужная версия метода выбирается во время работы программы.
class abstract_data_t {
public:
    // Деструктор виртуальный, чтобы delete через указатель на интерфейс
    // вызвал деструктор наследника.
    virtual ~abstract_data_t() = default;

    virtual bool empty() const = 0;
    virtual size_t size() const = 0;

    virtual int& front() = 0;
    virtual int& back() = 0;
    virtual int& operator[](size_t index) = 0;
    virtual const int& operator[](size_t index) const = 0;

    virtual void push(int value) = 0;
    virtual void pop() = 0;
    virtual void extend(const abstract_data_t& other) = 0;

    // Присваивание виртуальное, чтобы *w = *v скопировало данные наследника.
    virtual abstract_data_t& operator=(const abstract_data_t& other) = 0;

    // Сравнению хватает size() и [], поэтому оно одно на всех наследников.
    friend bool operator==(const abstract_data_t& a, const abstract_data_t& b) {
        if (a.size() != b.size()) {
            return false;
        }
        for (size_t index = 0; index < a.size(); ++index) {
            if (a[index] != b[index]) {
                return false;
            }
        }
        return true;
    }

    friend bool operator!=(const abstract_data_t& a, const abstract_data_t& b) {
        return !(a == b);
    }

protected:
    // Эти конструкторы вызывают только наследники.
    abstract_data_t() = default;
    abstract_data_t(const abstract_data_t&) = default;
};

// Очередь с приоритетом на двоичной куче, сверху самый маленький элемент.
// front() - верх кучи, back() - последний элемент массива кучи.
class PriorityQueue : public abstract_data_t {
private:
    Vector elements;

    void sift_up(size_t index) {
        while (index > 0) {
            size_t parent = (index - 1) / 2;
            if (elements[parent] <= elements[index]) {
                break;
            }
            std::swap(elements[parent], elements[index]);
            index = parent;
        }
    }

    void sift_down(size_t index) {
        while (true) {
            size_t left = 2 * index + 1;
            size_t right = 2 * index + 2;
            size_t smallest = index;
            if (left < size() && elements[left] < elements[smallest]) {
                smallest = left;
            }
            if (right < size() && elements[right] < elements[smallest]) {
                smallest = right;
            }
            if (smallest == index) {
                break;
            }
            std::swap(elements[index], elements[smallest]);
            index = smallest;
        }
    }

public:
    PriorityQueue() = default;

    PriorityQueue(std::initializer_list<int> values) {
        for (int value : values) {
            push(value);
        }
    }

    PriorityQueue(const PriorityQueue& other) = default;

    // Присваиваю любой контейнер, сохраняя порядок его элементов.
    // Собираю данные отдельно: other может быть этой же очередью.
    PriorityQueue& operator=(const abstract_data_t& other) override {
        Vector copy;
        for (size_t index = 0; index < other.size(); ++index) {
            copy.push_back(other[index]);
        }
        elements.swap(copy);
        return *this;
    }

    // Без этого метода компилятор создал бы своё присваивание,
    // а оно вызывает чисто виртуальный operator= интерфейса.
    PriorityQueue& operator=(const PriorityQueue& other) {
        elements = other.elements;
        return *this;
    }

    bool empty() const override {
        return elements.empty();
    }

    size_t size() const override {
        return elements.size();
    }

    // Как и в Vector, обращаться к элементам пустой очереди нельзя.
    int& front() override {
        return elements[0];
    }

    int& back() override {
        return elements.back();
    }

    int& operator[](size_t index) override {
        return elements[index];
    }

    const int& operator[](size_t index) const override {
        return elements[index];
    }

    void push(int value) override {
        elements.push_back(value);
        sift_up(size() - 1);
    }

    // Удаляю самый маленький элемент.
    void pop() override {
        if (empty()) {
            return;
        }
        elements[0] = elements.back();
        elements.pop_back();
        sift_down(0);
    }

    // Добавляю все элементы другого контейнера.
    // Сначала копирую их: other может быть этой же очередью.
    void extend(const abstract_data_t& other) override {
        PriorityQueue copy;
        copy = other;
        for (size_t index = 0; index < copy.size(); ++index) {
            push(copy[index]);
        }
    }
};

}

using lab6::abstract_data_t;
using container = lab6::PriorityQueue;

int main() {
    abstract_data_t *v = new container({2, 3, 5, 7});
    assert(!v->empty());
    v->push(11);
    assert(11 == v->back());
    assert(11 == (*v)[v->size() - 1]);
    v->extend(container({13, 17, 19}));
    assert(8 == v->size());
    abstract_data_t *w = new container();
    assert(w->empty());
    *w = *v;
    assert(*w == *v);
    (*w)[0] = 0;
    assert(0 == w->front());
    w->pop();
    assert(17 == w->back());
    assert(7 == w->size());

    delete v;
    delete w;
}
