#pragma once

#include "meow_core.hpp"
#include <Windows.h>
#include <optional>
#include <string>
#include <utility>

namespace meow {

class NotepadPilot {
public:
    ~NotepadPilot();
    void setAdapterPath(std::wstring path) { adapterPath_ = std::move(path); }
    void reset();
    bool undo();
    const std::wstring& lastBefore() const { return undoSentence_; }
    std::wstring lastAfter() const { return undoAfter_.substr(undoStart_,undoEnd_-undoStart_); }
    std::optional<Result> tick(const Style& style, Engine& engine);
    const std::wstring& diagnostic() const { return diagnostic_; }
    const std::wstring& status() const { return status_; }

private:
    HMODULE module_{};
    HHOOK hook_{};
    HWND edit_{};
    DWORD thread_{};
    bool anchored_{};
    unsigned bufferCapacity_{};
    std::wstring baseline_;
    std::wstring undoBefore_, undoAfter_, undoSentence_;
    HWND undoTarget_{};
    unsigned undoStart_{}, undoEnd_{};
    ULONGLONG undoTime_{};
    std::wstring adapterPath_;
    std::optional<unsigned> pendingCaret_;
    ULONGLONG stableSince_{};
    std::wstring status_ = L"waiting";
    std::wstring diagnostic_ = L"等待可安全处理的文本框获得焦点。";
};

} // namespace meow
