#include "public_codec.hpp"
#include "meow_core.hpp"
#include <Windows.h>
#include <cstdint>
#include <cwchar>
#include <cstring>

namespace meow {
namespace {
constexpr wchar_t symbols[] = {L'喵', L'咪', L'呜', L'嗷'};
constexpr size_t maxBytes = 16384;
constexpr size_t headerSize = 13;
constexpr size_t symbolColumns = 4;

uint32_t crc32(const std::string& bytes) {
    uint32_t crc = 0xffffffffu;
    for (unsigned char byte : bytes) {
        crc ^= byte;
        for (int bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320u : 0);
    }
    return ~crc;
}

void appendLe32(std::string& out, uint32_t value) {
    out.push_back(static_cast<char>(value & 0xff));
    out.push_back(static_cast<char>((value >> 8) & 0xff));
    out.push_back(static_cast<char>((value >> 16) & 0xff));
    out.push_back(static_cast<char>((value >> 24) & 0xff));
}

uint32_t readLe32(const std::string& bytes, size_t offset) {
    return static_cast<uint32_t>(static_cast<unsigned char>(bytes[offset])) |
           (static_cast<uint32_t>(static_cast<unsigned char>(bytes[offset + 1])) << 8) |
           (static_cast<uint32_t>(static_cast<unsigned char>(bytes[offset + 2])) << 16) |
           (static_cast<uint32_t>(static_cast<unsigned char>(bytes[offset + 3])) << 24);
}

std::wstring hex8(uint32_t value) {
    wchar_t buffer[9]{};
    swprintf_s(buffer, L"%08X", value);
    return buffer;
}

bool readHex8(const std::wstring& text, size_t offset, uint32_t& out) {
    if (text.size() < offset + 8) return false;
    out = 0;
    for (size_t i = offset; i < offset + 8; ++i) {
        const wchar_t c = text[i];
        const int digit = c >= L'0' && c <= L'9' ? c - L'0' : c >= L'A' && c <= L'F' ? c - L'A' + 10 : -1;
        if (digit < 0) return false;
        out = (out << 4) | static_cast<uint32_t>(digit);
    }
    return true;
}

int symbolIndex(wchar_t c) {
    for (int i = 0; i < 4; ++i) if (symbols[i] == c) return i;
    return -1;
}

bool isPunctuation(wchar_t c) {
    // 只把标点和空白当“句子装饰”跳过；其他字符一律视为无效，防止把普通中文误判成密文。
    static const wchar_t punctuation[] =
        L"，。！？、；：～…·「」『』（）()[]{}<>《》〈〉“”‘’\"' \t\r\n";
    return c && wcschr(punctuation, c) != nullptr;
}

std::wstring renderMeow(const std::string& bytes) {
    std::wstring out;
    out.reserve(bytes.size() * symbolColumns + bytes.size() / 6 + 2);
    size_t count = 0;
    for (unsigned char byte : bytes) {
        for (int shift = 6; shift >= 0; shift -= 2) {
            if (count && count % 96 == 0) out += L"。\n";
            else if (count && count % 24 == 0) out += L"，";
            out += symbols[(byte >> shift) & 3];
            ++count;
        }
    }
    out += L"。";
    return out;
}

std::wstring utf8ToWide(const std::string& utf8) {
    if (utf8.empty()) return {};
    const int chars = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    if (chars <= 0) return {};
    std::wstring plain(static_cast<size_t>(chars), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), static_cast<int>(utf8.size()), plain.data(), chars) != chars) return {};
    return plain;
}

PublicCodecResult decodeLegacy(const std::wstring& encoded) {
    if (encoded.size() < 23 || encoded.rfind(L"M4U1:", 0) != 0) return {false, L"", L"喵语版本或格式无效"};
    uint32_t size = 0, expectedCrc = 0;
    if (!readHex8(encoded, 5, size) || encoded[13] != L':' || !readHex8(encoded, 14, expectedCrc) || encoded[22] != L':' || size > maxBytes) return {false, L"", L"喵语头部无效"};
    std::string utf8;
    utf8.reserve(size);
    unsigned char byte = 0;
    int symbolsInByte = 0;
    for (size_t i = 23; i < encoded.size(); ++i) {
        const wchar_t c = encoded[i];
        if (c == L'，' || c == L'。' || c == L'\n' || c == L'\r' || c == L' ') continue;
        const int digit = symbolIndex(c);
        if (digit < 0) return {false, L"", L"喵语含有无效符号"};
        byte = static_cast<unsigned char>((byte << 2) | digit);
        if (++symbolsInByte == 4) {
            if (utf8.size() >= size) return {false, L"", L"喵语长度不匹配"};
            utf8 += static_cast<char>(byte);
            byte = 0;
            symbolsInByte = 0;
        }
    }
    if (symbolsInByte || utf8.size() != size || crc32(utf8) != expectedCrc) return {false, L"", L"喵语不完整或已损坏"};
    const auto plain = utf8ToWide(utf8);
    if (!utf8.empty() && plain.empty()) return {false, L"", L"喵语正文不是有效的 UTF-8"};
    if (Engine::codePointCount(plain) > 4096) return {false, L"", L"喵语正文超过限制"};
    return {true, plain, L""};
}
}

PublicCodecResult publicEncode(const std::wstring& plain) {
    if (Engine::codePointCount(plain) > 4096) return {false, L"", L"正文超过 4096 字符"};
    const int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, plain.data(), static_cast<int>(plain.size()), nullptr, 0, nullptr, nullptr);
    if (bytes < 0 || (bytes == 0 && !plain.empty()) || bytes > static_cast<int>(maxBytes)) return {false, L"", L"正文编码无效或超过 16 KiB"};
    std::string utf8(static_cast<size_t>(bytes), '\0');
    if (bytes && WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, plain.data(), static_cast<int>(plain.size()), utf8.data(), bytes, nullptr, nullptr) != bytes) return {false, L"", L"正文编码失败"};

    // v2：不再暴露 M4U1/十六进制头，整段（含长度与校验）都变成喵/咪/呜/嗷，
    // 再按 24 个符号加逗号、96 个符号加句号，读起来像一篇喵语短文。
    std::string payload;
    payload.reserve(headerSize + utf8.size());
    payload.append("M4U1", 4);
    payload.push_back(2);
    appendLe32(payload, static_cast<uint32_t>(utf8.size()));
    appendLe32(payload, crc32(utf8));
    payload += utf8;
    return {true, renderMeow(payload), L""};
}

PublicCodecResult publicDecode(const std::wstring& encoded) {
    // 兼容旧版 M4U1:... 密文；新密文只含喵/咪/呜/嗷与标点。
    if (encoded.rfind(L"M4U1:", 0) == 0) return decodeLegacy(encoded);
    std::wstring filtered;
    filtered.reserve(encoded.size());
    for (wchar_t c : encoded) {
        if (symbolIndex(c) >= 0) filtered += c;
        else if (!isPunctuation(c)) return {false, L"", L"喵语含有无效符号"};
    }
    if (filtered.empty()) return {false, L"", L"喵语正文为空"};
    if (filtered.size() % symbolColumns != 0) return {false, L"", L"喵语不完整"};
    std::string payload;
    payload.reserve(filtered.size() / symbolColumns);
    unsigned char byte = 0;
    int inByte = 0;
    for (wchar_t c : filtered) {
        byte = static_cast<unsigned char>((byte << 2) | symbolIndex(c));
        if (++inByte == 4) {
            payload += static_cast<char>(byte);
            byte = 0;
            inByte = 0;
        }
    }
    if (payload.size() < headerSize || std::memcmp(payload.data(), "M4U1", 4) != 0) return {false, L"", L"这不是有效的喵语密文"};
    if (static_cast<unsigned char>(payload[4]) != 2) return {false, L"", L"喵语版本不受支持"};
    const uint32_t size = readLe32(payload, 5);
    const uint32_t expectedCrc = readLe32(payload, 9);
    if (size > maxBytes || payload.size() != headerSize + size) return {false, L"", L"喵语长度不匹配"};
    const std::string utf8 = payload.substr(headerSize);
    if (crc32(utf8) != expectedCrc) return {false, L"", L"喵语不完整或已损坏"};
    const auto plain = utf8ToWide(utf8);
    if (!utf8.empty() && plain.empty()) return {false, L"", L"喵语正文不是有效的 UTF-8"};
    if (Engine::codePointCount(plain) > 4096) return {false, L"", L"喵语正文超过限制"};
    return {true, plain, L""};
}
}
