// The same "sensor" abstraction twice: with virtual functions and with templates (CRTP).
// Build: g++ -std=c++20 -Wall -Wextra dynamic_vs_static.cpp -o dynamic_vs_static && ./dynamic_vs_static
#include <array>
#include <cstdint>
#include <cstdio>

// ---- Dynamic polymorphism: interface + virtual functions ------------------
class ISensor {
public:
    virtual ~ISensor() = default;                 // virtual: deleting through ISensor* is safe
    virtual std::int32_t read() = 0;              // pure virtual: must be overridden
    virtual const char* name() const = 0;
};

class TemperatureSensor final : public ISensor {  // final: nothing derives from it
public:
    std::int32_t read() override { return 2350; } // 23.50 degC
    const char* name() const override { return "temperature"; }
};

class LightSensor final : public ISensor {
public:
    std::int32_t read() override { return 300; }
    const char* name() const override { return "light"; }
};

// One function works with every sensor; the call is resolved at run time via the vtable.
void log_all(const std::array<ISensor*, 2>& sensors) {
    for (ISensor* s : sensors) {
        std::printf("  %-12s %ld\n", s->name(), static_cast<long>(s->read()));
    }
}

// ---- Static polymorphism: CRTP -------------------------------------------
// The base knows the derived type at compile time, so calls are direct and inlinable.
template <typename Derived>
class SensorBase {
public:
    std::int32_t read_filtered() {
        const std::int32_t raw = static_cast<Derived*>(this)->read_raw();
        filtered_ = (filtered_ * 3 + raw) / 4;   // shared behaviour lives in the base
        return filtered_;
    }
private:
    std::int32_t filtered_ = 0;
};

class PressureSensor : public SensorBase<PressureSensor> {
public:
    std::int32_t read_raw() { return 1013; }
};

template <typename Sensor>                        // any type with read_filtered()
void log_one(Sensor& s) {
    std::printf("  filtered    %ld\n", static_cast<long>(s.read_filtered()));
}

// ---- Size --------------------------------------------------------------
struct Plain { std::int32_t value; std::int32_t read() { return value; } };
struct WithVirtual { std::int32_t value; virtual ~WithVirtual() = default; virtual std::int32_t read() { return value; } };

int main() {
    TemperatureSensor t;
    LightSensor l;
    std::printf("virtual:\n");
    log_all({&t, &l});

    std::printf("CRTP:\n");
    PressureSensor p;
    for (int i = 0; i < 3; ++i) {
        log_one(p);
    }

    std::printf("sizeof(Plain) = %zu, sizeof(WithVirtual) = %zu (hidden vptr)\n",
                sizeof(Plain), sizeof(WithVirtual));
    return 0;
}
