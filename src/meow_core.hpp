#pragma once

#include <cstdint>
#include <random>
#include <string>

namespace meow {

enum class Cadence { Normal, More, Random };

struct Style {
    std::wstring suffix = L"喵";
    int repeat = 1;
    bool randomRepeat = false;
    int probability = 100;
    bool beforePunctuation = true;
    Cadence cadence = Cadence::Normal;
    bool avoidDuplicates = true;
    bool safetyEnabled = true;
};

struct Result {
    std::wstring text;
    int convertedSentences = 0;
    int generatedSuffixes = 0;
    int protectedLines = 0;
};

class Engine {
public:
    explicit Engine(uint32_t seed = std::random_device{}());
    Result convert(const std::wstring& input, const Style& style);
    Result reverse(const std::wstring& input, const Style& style) const;

    static bool looksLikeCodeOrSensitive(const std::wstring& line);
    static std::wstring normalizeSuffix(const std::wstring& suffix);
    static int codePointCount(const std::wstring& text);

private:
    std::mt19937 rng_;
};

} // namespace meow

