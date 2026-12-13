# A warning set for embedded C++ (GCC and Clang). Include it and call
#   embedded_warnings(<target>)
function(embedded_warnings target)
    target_compile_options(${target} PRIVATE
        -Wall -Wextra -Wpedantic
        -Wshadow                 # a local hides a member or another local
        -Wconversion             # silent narrowing: int -> uint8_t, float -> int
        -Wsign-conversion        # signed <-> unsigned
        -Wold-style-cast         # C casts hide reinterpret_cast
        -Wcast-align             # unaligned access through a cast pointer
        -Wnull-dereference
        -Wdouble-promotion       # float silently computed as double (slow on a single-precision FPU)
        -Wformat=2
        -Wundef                  # #if on an undefined macro
        -Wnon-virtual-dtor       # polymorphic class without a virtual destructor
        -Woverloaded-virtual
        -Werror
    )
endfunction()
