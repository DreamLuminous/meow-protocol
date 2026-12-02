#pragma once

#include <Windows.h>
#include <cstdint>
#include <limits>
#include <optional>

namespace meow::notepad {

enum class Editor { Classic, Store };
struct Target { HWND edit{}; DWORD thread{}; DWORD process{}; Editor kind{}; };

std::optional<Target> focusedTarget();
bool busyModifiers();
bool editorFocused(const Target& target);
inline constexpr unsigned indexLimit = unsigned((std::numeric_limits<int>::max)() - 1);
inline constexpr unsigned unknown = 0, ready = 1, composing = 2, applied = 3,
    rejected = 4, needSpace = 5, selectionBusy = 6;

struct Exchange {
    HWND target{};
    DWORD owner{};
    LONG claim{};
    LONG canceled{};
    unsigned result{};
    unsigned size{};
    unsigned caret{};
    unsigned start{};
    unsigned end{};
    unsigned replacementLength{};
    bool write{};
    unsigned capacity{};
    unsigned replacementCapacity{};
    wchar_t* contents() { return reinterpret_cast<wchar_t*>(this + 1); }
    wchar_t* replacement() { return contents() + std::size_t(capacity) + 1; }
    std::size_t bytes() const {
        if (capacity > indexLimit || replacementCapacity > indexLimit) return 0;
        return sizeof(Exchange) + (std::size_t(capacity) + replacementCapacity + 2) * sizeof(wchar_t);
    }
};

UINT message();
void mappingName(wchar_t (&name)[120], WPARAM token, LPARAM process);

} // namespace meow::notepad
