// Type-safe interfaces without exceptions: enum class, [[nodiscard]],
// std::string_view, std::optional, std::span and a small result type.
// Build: g++ -std=c++20 -Wall -Wextra command_parser.cpp -o command_parser && ./command_parser
#include <array>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <span>
#include <string_view>

enum class Command : std::uint8_t { LedOn, LedOff, SetRate };

enum class ParseError : std::uint8_t { Empty, UnknownCommand, MissingArgument, BadNumber };

// A minimal result type: either a value or an error. (C++23 has std::expected.)
template <typename T, typename E>
class [[nodiscard]] Result {
public:
    static Result ok(T v) { return Result(v, E{}, true); }
    static Result fail(E e) { return Result(T{}, e, false); }
    bool has_value() const { return ok_; }
    const T& value() const { return value_; }
    E error() const { return error_; }
private:
    Result(T v, E e, bool ok) : value_(v), error_(e), ok_(ok) {}
    T value_;
    E error_;
    bool ok_;
};

struct Request {
    Command cmd;
    std::uint32_t arg;
};

// string_view: a pointer + length into the caller's buffer. No copy, no strlen, no heap.
std::optional<std::uint32_t> to_number(std::string_view s) {
    std::uint32_t v = 0;
    const auto [end, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
    if (ec != std::errc{} || end != s.data() + s.size()) {
        return std::nullopt;                       // "no value", not a magic -1
    }
    return v;
}

Result<Request, ParseError> parse(std::string_view line) {
    if (line.empty()) {
        return Result<Request, ParseError>::fail(ParseError::Empty);
    }
    if (line == "LED ON")  return Result<Request, ParseError>::ok({Command::LedOn, 0U});
    if (line == "LED OFF") return Result<Request, ParseError>::ok({Command::LedOff, 0U});
    if (line.starts_with("RATE")) {
        if (line.size() <= 5U) {
            return Result<Request, ParseError>::fail(ParseError::MissingArgument);
        }
        const auto n = to_number(line.substr(5U));
        if (!n) {
            return Result<Request, ParseError>::fail(ParseError::BadNumber);
        }
        return Result<Request, ParseError>::ok({Command::SetRate, *n});
    }
    return Result<Request, ParseError>::fail(ParseError::UnknownCommand);
}

// span: a view of contiguous elements that keeps the length with the pointer.
[[nodiscard]] std::uint32_t sum(std::span<const std::uint8_t> bytes) {
    std::uint32_t s = 0U;
    for (std::uint8_t b : bytes) {
        s += b;
    }
    return s;
}

const char* to_string(ParseError e) {
    switch (e) {                                   // -Wswitch warns if a value is missing
        case ParseError::Empty:           return "empty line";
        case ParseError::UnknownCommand:  return "unknown command";
        case ParseError::MissingArgument: return "missing argument";
        case ParseError::BadNumber:       return "bad number";
    }
    return "?";
}

int main() {
    constexpr std::array<std::string_view, 5> kLines = {"LED ON", "RATE 250", "RATE x", "RATE", "BLINK"};
    for (std::string_view line : kLines) {
        const auto r = parse(line);
        if (r.has_value()) {
            // "%.*s": a string_view is not null-terminated, so pass its length
            std::printf("%-9.*s -> command %u, arg %u\n", static_cast<int>(line.size()), line.data(),
                        static_cast<unsigned>(r.value().cmd), static_cast<unsigned>(r.value().arg));
        } else {
            std::printf("%-9.*s -> error: %s\n", static_cast<int>(line.size()), line.data(),
                        to_string(r.error()));
        }
    }
    // parse("LED ON");   // warning: ignoring return value (Result is [[nodiscard]])

    const std::array<std::uint8_t, 4> frame = {1, 2, 3, 4};
    std::printf("sum = %u\n", static_cast<unsigned>(sum(frame)));   // array converts to span
    return 0;
}
