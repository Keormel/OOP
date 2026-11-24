#include <cassert>
#include <initializer_list>
#include <iostream>
#include <sstream>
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
        reserve(values.size());
        for (int value : values) {
            push_back(value);
        }
    }

    // Копирую элементы другого вектора.
    Vector(const Vector& other) {
        reserve(other.length);
        for (size_t index = 0; index < other.length; ++index) {
            elements[index] = other.elements[index];
        }
        length = other.length;
    }

    // Переношу память из временного вектора.
    Vector(Vector&& other) noexcept {
        swap(other);
    }

    // Освобождаю выделенную память.
    ~Vector() {
        delete[] elements;
    }

    // Заменяю содержимое текущего вектора.
    Vector& operator=(Vector other) noexcept {
        swap(other);
        return *this;
    }

    // Увеличиваю вместимость вектора.
    void reserve(size_t count) {
        if (count <= capacity) {
            return;
        }
        int* replacement = new int[count];
        for (size_t index = 0; index < length; ++index) {
            replacement[index] = elements[index];
        }
        delete[] elements;
        elements = replacement;
        capacity = count;
    }

    // Добавляю элемент в конец.
    void push_back(int value) {
        if (length == capacity) {
            reserve(capacity == 0 ? 1 : capacity * 2);
        }
        elements[length++] = value;
    }

    // Удаляю последний элемент.
    void pop_back() {
        if (!empty()) {
            --length;
        }
    }

    // Очищаю вектор, сохраняя память.
    void clear() {
        length = 0;
    }

    // Возвращаю количество элементов.
    size_t size() const {
        return length;
    }

    // Проверяю, пустой ли вектор.
    bool empty() const {
        return length == 0;
    }

    // Получаю элемент для изменения.
    int& operator[](size_t index) {
        return elements[index];
    }

    // Получаю элемент только для чтения.
    const int& operator[](size_t index) const {
        return elements[index];
    }

    // Получаю последний элемент.
    int& back() {
        return elements[length - 1];
    }

    // Возвращаю указатель на массив элементов.
    int* data() {
        return elements;
    }

    // Сравниваю векторы по содержимому.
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

    // Проверяю, что векторы не равны.
    bool operator!=(const Vector& other) const {
        return !(*this == other);
    }

    // Сравниваю векторы по порядку элементов.
    bool operator<(const Vector& other) const {
        size_t common = length < other.length ? length : other.length;
        for (size_t index = 0; index < common; ++index) {
            if (elements[index] != other.elements[index]) {
                return elements[index] < other.elements[index];
            }
        }
        return length < other.length;
    }

    // Проверяю, что текущий вектор больше.
    bool operator>(const Vector& other) const {
        return other < *this;
    }

    // Проверяю, что текущий вектор не больше.
    bool operator<=(const Vector& other) const {
        return !(other < *this);
    }

    // Проверяю, что текущий вектор не меньше.
    bool operator>=(const Vector& other) const {
        return !(*this < other);
    }

    // Меняю местами два вектора.
    void swap(Vector& other) noexcept {
        std::swap(elements, other.elements);
        std::swap(length, other.length);
        std::swap(capacity, other.capacity);
    }

    // Вывожу элементы в поток.
    friend std::ostream& operator<<(std::ostream& out, const Vector& vector) {
        for (size_t index = 0; index < vector.length; ++index) {
            out << vector.elements[index] << " ";
        }
        out << std::endl;
        return out;
    }

    // Читаю элементы из потока до его конца.
    friend std::istream& operator>>(std::istream& in, Vector& vector) {
        vector.clear();
        int value;
        while (in >> value) {
            vector.push_back(value);
        }
        return in;
    }
};

namespace lab3 {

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
    PriorityQueue() = default;
    PriorityQueue(const PriorityQueue&) = default;
    PriorityQueue(PriorityQueue&&) noexcept = default;
    PriorityQueue& operator=(const PriorityQueue&) = default;
    PriorityQueue& operator=(PriorityQueue&&) noexcept = default;

    explicit PriorityQueue(Vector values) : Vector(std::move(values)) {
        for (size_t index = size() / 2; index > 0; --index) {
            sift_down(index - 1);
        }
    }

    PriorityQueue(std::initializer_list<int> values) : Vector() {
        for (int value : values) {
            push(value);
        }
    }

    size_t length() const {
        return size();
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

    // есть ли число в очереди
    bool contains(int value) const {
        for (size_t i = 0; i < size(); i++) {
            if ((*this)[i] == value) {
                return true;
            }
        }
        return false;
    }

    // сколько раз число встречается в очереди
    size_t count(int value) const {
        size_t result = 0;
        for (size_t i = 0; i < size(); i++) {
            if ((*this)[i] == value) {
                result++;
            }
        }
        return result;
    }

};

}

int main() {
    std::stringstream ss{"1 3 5 7 9"};
    Vector values{1, 3, 5, 7, 9};
    lab3::PriorityQueue a(values);
    assert(5 == a.length());
    assert(1 == a.top());
    ss >> a;
    assert(5 == a.length());
    assert(1 == a[0]);
    assert(9 == a[4]);
    std::cout << a;
    lab3::PriorityQueue b{a};
    assert(a == b);
    assert(3 == b[1]);
    assert(7 == b[3]);
    b[4] = 0;
    assert(0 == b[4]);
    assert(!b.contains(9));
    assert(b < a);
    assert(a > b);
    std::cout << b;
    lab3::PriorityQueue c;
    assert(0 == c.length());
    c = b;
    assert(b == c);
    c[1] = c[2] = 7;
    assert(7 == c[1]);
    assert(7 == c[2]);
    assert(3 == c.count(7));
    std::cout << c;
}
