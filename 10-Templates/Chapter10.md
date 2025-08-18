
# Chapter 10: Templates

Templates in C++ let you write **generic, reusable code** without repeating logic for different data types. This is especially useful in embedded systems for creating **type-safe drivers, buffers, containers, or algorithms**.

---

## 🧪 1. Function Templates

### 🔹 Definition
A **function template** allows a single function to operate on **different data types**.

### ✅ Syntax
```cpp
template <typename T>
T max(T a, T b) {
    return (a > b) ? a : b;
}
```

### ✅ Example
```cpp
int a = max(3, 5);         // T = int
float b = max(2.3f, 1.9f); // T = float
```

---

## 🧱 2. Class Templates

### 🔹 Definition
A **class template** allows defining a class with generic types.

```cpp
template <typename T>
class Box {
    T value;
public:
    Box(T val) : value(val) {}
    T get() const { return value; }
};
```

### ✅ Usage
```cpp
Box<int> b1(42);
Box<float> b2(3.14f);
```

---

## 🔠 3. Template Arguments

### ✅ Type + Non-Type Parameters

```cpp
template <typename T, int SIZE>
class FixedArray {
    T data[SIZE];
public:
    T& operator[](int i) { return data[i]; }
};
```

```cpp
FixedArray<int, 4> array;
array[0] = 10;
```

---

## 🎯 4. Template Specialization

### 🔹 Full Specialization

```cpp
template <typename T>
class Printer {
public:
    void print(T val) {
        std::cout << val << std::endl;
    }
};

template <>
class Printer<bool> {
public:
    void print(bool val) {
        std::cout << (val ? "true" : "false") << std::endl;
    }
};
```

---

## ⚙️ 5. Dependent Names and `typename`

Use `typename` to clarify that a nested name is a type, not a static member or variable.

```cpp
template <typename T>
void func() {
    typename T::NestedType val;
}
```

---

## ⚖️ 6. Avoiding Code Bloat

### ❗ Problem:
Every instantiation of a template for a new type generates a **new version of the code**, possibly increasing binary size.

### ✅ Solutions:
- Avoid unnecessary instantiations
- Use `.tpp` files to separate template logic from headers
- Use templates for performance-critical or reusable logic

---

## 🔁 Embedded System Example

```cpp
template <typename T, int N>
class RingBuffer {
    T buffer[N];
    int head = 0;
    int tail = 0;
public:
    void push(T val) {
        buffer[head] = val;
        head = (head + 1) % N;
    }

    T pop() {
        T val = buffer[tail];
        tail = (tail + 1) % N;
        return val;
    }
};
```

### ✅ Use Case:
```cpp
RingBuffer<uint8_t, 16> uart_rx_buffer;
RingBuffer<float, 8> sensor_data;
```

---

## ✅ Summary Table

| Feature                | Description                                       |
|------------------------|---------------------------------------------------|
| Function Template       | Generic functions for all types                  |
| Class Template          | Generic containers and drivers                   |
| Template Arguments      | Types, constants, etc.                           |
| Specialization          | Customize behavior for specific types            |
| `typename`              | Needed when referring to dependent types         |
| Code Bloat              | One instantiation per type ➜ manage carefully    |
