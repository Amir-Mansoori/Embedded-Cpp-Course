
# Chapter 11: Introduction to Standard Libraries

The C++ Standard Library offers a rich set of containers, algorithms, utilities, and abstractions that simplify software development and improve maintainability — even in embedded systems with STL subsets.

---

## Topics Covered

- Summary of standard C and C++ libraries
- Container classes (`vector`, `map`, `set`, etc.)
- Unordered containers (`unordered_map`, `unordered_set`)
- Container adapters (`stack`, `queue`, `priority_queue`)
- Initializer lists
- Common container methods
- Custom allocators
- `std::array`
- Iterators and range-for loops
- Predicates, function objects, `std::bind`, lambdas
- Filling, transforming, searching, sorting
- Summary of algorithms

---

## 1. Container Classes

### `std::vector`
```cpp
std::vector<int> v = {1, 2, 3};
v.push_back(4);
```

### `std::map`
```cpp
std::map<std::string, int> ages;
ages["Ali"] = 30;
```

### `std::set`
```cpp
std::set<int> s = {3, 1, 2, 2}; // unique, sorted
```

---

## 2. Unordered Containers

### `std::unordered_map`
```cpp
std::unordered_map<std::string, int> table;
table["key"] = 123;
```

### `std::unordered_set`
```cpp
std::unordered_set<int> nums = {1, 2, 2, 3};
```

---

## 3. Container Adapters

- `std::stack<T>`
- `std::queue<T>`
- `std::priority_queue<T>`

```cpp
std::stack<int> s;
s.push(10);
s.pop();
```

---

## 4. Initializer Lists

```cpp
std::vector<int> v = {1, 2, 3, 4};
```

---

## 5. Common Container Methods

```cpp
v.size();
v.empty();
v.clear();
v.front();
v.back();
```

---

## 6. Custom Allocators

Custom allocators allow control over memory behavior, useful in embedded systems.

---

## 7. `std::array`

```cpp
std::array<int, 4> a = {1, 2, 3, 4};
```

---

## 8. Iterators and Range-based Loops

### Iterator
```cpp
for (auto it = v.begin(); it != v.end(); ++it) {
    std::cout << *it << " ";
}
```

### Range-based
```cpp
for (int x : v) {
    std::cout << x << " ";
}
```

---

## 9. Predicates, Function Objects, `std::bind`, Lambdas

### Lambda
```cpp
auto even = [](int x) { return x % 2 == 0; };
std::count_if(v.begin(), v.end(), even);
```

### `std::function` and `std::bind`
```cpp
std::function<int(int)> f = std::bind(std::plus<>(), 2, std::placeholders::_1);
f(5); // 7
```

---

## 10. Algorithms

```cpp
std::sort(v.begin(), v.end());
std::find(v.begin(), v.end(), 3);
std::count(v.begin(), v.end(), 4);
```

---

## Summary Table

| Feature              | Use Case                          |
|----------------------|-----------------------------------|
| `std::vector`        | Dynamic arrays                    |
| `std::map`           | Sorted key-value pairs            |
| `std::unordered_map` | Fast hash lookup                  |
| `std::stack`         | Stack interface                   |
| `std::array`         | Fixed-size safe array             |
| Iterators            | Generic looping                   |
| Lambdas              | Inline functions with context     |
| Algorithms           | Search, sort, transform, count    |
