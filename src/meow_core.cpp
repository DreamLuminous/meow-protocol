#include "meow_core.hpp"

#include <algorithm>
#include <cwctype>
#include <regex>
#include <vector>

namespace meow {
namespace {

bool isSentenceMark(wchar_t ch) {
    return ch == L'。' || ch == L'！' || ch == L'？' || ch == L'!' || ch == L'?' || ch == L'.';
}
bool isClauseMark(wchar_t ch) {
    return isSentenceMark(ch) || ch == L'，' || ch == L'、' || ch == L',' || ch == L'；' || ch == L';' || ch == L'：' || ch == L':';
}

bool isClosingMark(wchar_t ch) {
    return ch == L'”' || ch == L'’' || ch == L'」' || ch == L'』' ||
           ch == L'）' || ch == L')' || ch == L']' || ch == L'}' || ch == L'"';
}

bool endsWith(const std::wstring& value, const std::wstring& ending) {
    return value.size() >= ending.size() &&
           value.compare(value.size() - ending.size(), ending.size(), ending) == 0;
}

std::wstring repeatSuffix(const std::wstring& suffix, int count) {
    std::wstring out;
    for (int i = 0; i < count; ++i) out += suffix;
    return out;
}

size_t punctuationInsertionPoint(const std::wstring& value, size_t punctPos) {
    (void)value;
    return punctPos;
}

} // namespace

Engine::Engine(uint32_t seed) : rng_(seed) {}

int Engine::codePointCount(const std::wstring& text) {
    int count = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        const wchar_t c = text[i];
        if (c >= 0xD800 && c <= 0xDBFF && i + 1 < text.size()) {
            const wchar_t n = text[i + 1];
            if (n >= 0xDC00 && n <= 0xDFFF) ++i;
        }
        ++count;
    }
    return count;
}

std::wstring Engine::normalizeSuffix(const std::wstring& suffix) {
    std::wstring out;
    for (size_t i = 0; i < suffix.size() && codePointCount(out) < 10; ++i) {
        wchar_t c = suffix[i];
        if (c == L'\r' || c == L'\n' || c == L'\t') continue;
        out += c;
        if (c >= 0xD800 && c <= 0xDBFF && i + 1 < suffix.size()) {
            const wchar_t n = suffix[i + 1];
            if (n >= 0xDC00 && n <= 0xDFFF) out += suffix[++i];
        }
    }
    if (out.empty()) out = L"喵";
    return out;
}

bool Engine::looksLikeCodeOrSensitive(const std::wstring& rawLine) {
    std::wstring line = rawLine;
    line.erase(line.begin(), std::find_if(line.begin(), line.end(), [](wchar_t c) { return !iswspace(c); }));
    if (line.empty()) return false;

    static const std::vector<std::wstring> tokens = {
        L"http://", L"https://", L"www.", L"@", L"\\\\", L":\\", L"/usr/", L"/home/",
        L"#include", L"import ", L"using ", L"namespace ", L"SELECT ", L"INSERT ", L"UPDATE ",
        L"DELETE ", L"CREATE TABLE", L"function ", L"const ", L"let ", L"var ", L"def ",
        L"class ", L"public:", L"private:", L"#!/", L"<?xml", L"<!DOCTYPE", L"param(",
        L"write-host", L"sudo ", L"npm ", L"git ", L"docker ", L"powershell ", L"cmd.exe"
    };
    std::wstring lower = line;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](wchar_t c) { return static_cast<wchar_t>(towlower(c)); });
    for (const auto& token : tokens) {
        std::wstring needle = token;
        std::transform(needle.begin(), needle.end(), needle.begin(), [](wchar_t c) { return static_cast<wchar_t>(towlower(c)); });
        if (lower.find(needle) != std::wstring::npos) return true;
    }
    if ((line.find(L'{') != std::wstring::npos && line.find(L'}') != std::wstring::npos) ||
        line.find(L"=>") != std::wstring::npos || line.find(L"::") != std::wstring::npos ||
        line.find(L"==") != std::wstring::npos ||
        line.find(L"$(") != std::wstring::npos || line.find(L"printf(") != std::wstring::npos ||
        line.find(L"console.") != std::wstring::npos) return true;
    // A semicolon is also ordinary clause punctuation. Protect code-like uses
    // without suppressing an entire line of natural language.
    if (line.find(L';') != std::wstring::npos &&
        std::regex_search(line, std::wregex(LR"([A-Za-z_][A-Za-z0-9_]*(\s*\([^。！？!?]*\)|\s*=\s*[^。！？!?]*)\s*;)"))) return true;
    if (std::regex_search(line, std::wregex(LR"([A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,})"))) return true;
    if (std::regex_search(line, std::wregex(LR"(^\s*[A-Za-z][A-Za-z0-9_]*\s*=\s*[^。！？!?]+[+*/^%-][^。！？!?]+[。！？!?]?$)"))) return true;
    return false;
}

Result Engine::convert(const std::wstring& input, const Style& rawStyle) {
    Style style = rawStyle;
    style.suffix = normalizeSuffix(style.suffix);
    style.repeat = std::clamp(style.repeat, 1, 5);
    style.probability = std::clamp(style.probability, 0, 100);
    while (style.repeat > 1 && codePointCount(style.suffix) * style.repeat > 20) --style.repeat;

    Result result;
    std::uniform_int_distribution<int> chance(1, 100);
    size_t lineStart = 0;
    while (lineStart <= input.size()) {
        size_t lineEnd = input.find(L'\n', lineStart);
        bool hasNewline = lineEnd != std::wstring::npos;
        if (!hasNewline) lineEnd = input.size();
        std::wstring line = input.substr(lineStart, lineEnd - lineStart);
        bool hadCr = !line.empty() && line.back() == L'\r';
        if (hadCr) line.pop_back();

        if (style.safetyEnabled && looksLikeCodeOrSensitive(line)) {
            result.text += line;
            ++result.protectedLines;
        } else {
            size_t segmentStart = 0;
            for (size_t i = 0; i < line.size(); ++i) {
                if (!(style.cadence == Cadence::Normal ? isSentenceMark(line[i]) : isClauseMark(line[i]))) continue;
                if (line[i] == L'.' && i > 0 && iswdigit(line[i - 1])) continue;
                size_t end = i + 1;
                while (end < line.size() && isClosingMark(line[end])) ++end;
                std::wstring sentence = line.substr(segmentStart, end - segmentStart);
                int repeats = style.randomRepeat ? std::uniform_int_distribution<int>(1, style.repeat)(rng_) : style.repeat;
                std::wstring addition = repeatSuffix(style.suffix, repeats);
                bool skip = style.probability == 0 || chance(rng_) > style.probability;
                if (style.cadence == Cadence::Random && chance(rng_) > 50) skip = true;

                if (style.avoidDuplicates) {
                    std::wstring beforePunct = sentence.substr(0, punctuationInsertionPoint(sentence, i - segmentStart));
                    if (endsWith(beforePunct, style.suffix) ||
                        line.compare(i + 1, style.suffix.size(), style.suffix) == 0) skip = true;
                }
                if (!skip) {
                    if (style.beforePunctuation) {
                        size_t localPunct = i - segmentStart;
                        sentence.insert(localPunct, addition);
                    } else {
                        sentence.insert(1 + i - segmentStart, addition);
                    }
                    ++result.convertedSentences;
                    result.generatedSuffixes += repeats;
                }
                result.text += sentence;
                segmentStart = end;
                i = end - 1;
            }
            result.text += line.substr(segmentStart);
        }
        if (hadCr) result.text += L'\r';
        if (hasNewline) result.text += L'\n';
        if (!hasNewline) break;
        lineStart = lineEnd + 1;
    }
    return result;
}

Result Engine::reverse(const std::wstring& input, const Style& rawStyle) const {
    Style style = rawStyle;
    style.suffix = normalizeSuffix(style.suffix);
    Result result;
    result.text = input;
    if (style.suffix.empty()) return result;

    size_t pos = 0;
    while (pos < result.text.size()) {
        size_t found = result.text.find(style.suffix, pos);
        if (found == std::wstring::npos) break;
        size_t after = found + style.suffix.size();
        bool valid = after == result.text.size() || isClauseMark(result.text[after]) ||
                     isClosingMark(result.text[after]) || result.text[after] == L'\r' || result.text[after] == L'\n';
        if (!valid && found > 0 && isClauseMark(result.text[found - 1])) valid = true;
        if (!valid && after + style.suffix.size() <= result.text.size() &&
            result.text.compare(after, style.suffix.size(), style.suffix) == 0) valid = true;
        if (valid) {
            result.text.erase(found, style.suffix.size());
            ++result.generatedSuffixes;
            pos = found;
        } else {
            pos = after;
        }
    }
    return result;
}

} // namespace meow

