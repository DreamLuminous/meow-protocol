#pragma once
#include <string>

namespace meow {
struct TransferResult { bool ok = false; std::wstring message; };
TransferResult exportProfile(const std::wstring& directory, const std::wstring& nickname,
                             const std::wstring& password, const std::wstring& destination);
TransferResult importProfile(const std::wstring& directory, const std::wstring& nickname,
                             const std::wstring& password, const std::wstring& source);
}
