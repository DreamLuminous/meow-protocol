#pragma once
#include <string>

namespace meow {
struct PublicCodecResult {
    bool ok = false;
    std::wstring text;
    std::wstring error;
};
PublicCodecResult publicEncode(const std::wstring& plain);
PublicCodecResult publicDecode(const std::wstring& encoded);
}
