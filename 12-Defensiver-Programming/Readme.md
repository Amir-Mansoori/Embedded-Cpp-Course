
# Chapter 12: Defensive Programming

Defensive programming is a practice that aims to improve software robustness, especially in embedded systems where failures can be costly or dangerous. It emphasizes writing reliable, predictable, and maintainable code.

---

## Topics Covered

- Coding standards
- Code analysis
- Compile-time assertions
- Run-time errors and handling
- Throwing and catching exceptions
- Standard exception classes
- Preventing memory leakage
- `std::unique_ptr`
- Exception specification
- Exceptions in Embedded Systems

---

## 1. Coding Standards

Consistent code style improves readability and maintenance. Common practices include:

- Clear naming conventions
- Avoiding magic numbers
- Using `const` and `constexpr` properly
- Minimizing use of global variables
- Limiting side-effects in functions

---

## 2. Code Analysis

Tools such as static analyzers help detect bugs early:
- `clang-tidy`
- `cppcheck`
- `valgrind`
- MISRA C++ guidelines (for embedded systems)

---

## 3. Compile-Time Assertions

Use `static_assert` to catch issues at compile time:

```cpp
static_assert(sizeof(int) == 4, "int must be 4 bytes");
```

---

## 4. Run-Time Errors and Exceptions

Use `try`/`catch` blocks to handle runtime issues:

```cpp
try {
    riskyFunction();
} catch (const std::exception& e) {
    std::cerr << "Error: " << e.what();
}
```

---

## 5. Standard Exception Classes

Examples:
- `std::runtime_error`
- `std::logic_error`
- `std::out_of_range`
- `std::invalid_argument`

---

## 6. Preventing Memory Leaks

Prefer RAII and smart pointers:
```cpp
std::unique_ptr<int> ptr = std::make_unique<int>(42);
```

---

## 7. Exception Specification (deprecated in modern C++)

Old style:
```cpp
void f() throw(std::bad_alloc); // discouraged
```

Modern C++:
```cpp
void f() noexcept;
```

---

## 8. Exceptions in Embedded Systems

Use with caution:
- Many embedded systems avoid exceptions due to code size and unpredictability.
- Alternatives include return codes, error structs, and assertions.
- In safety-critical systems, handle all errors explicitly.

---

## Summary

| Practice                  | Purpose                                      |
|---------------------------|----------------------------------------------|
| Coding standards          | Improve readability and maintainability      |
| Static analysis           | Catch bugs early in the dev cycle            |
| `static_assert`           | Validate assumptions at compile-time         |
| Exceptions                | Handle unexpected run-time situations        |
| Smart pointers            | Prevent memory leaks                         |
| RAII                     | Automatic cleanup of resources               |
| `noexcept`                | Communicate function safety                  |
