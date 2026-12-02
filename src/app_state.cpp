#include "app_state.hpp"

#include <Windows.h>
#include <ShlObj.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <ctime>
#include <cwctype>

namespace meow {
namespace {

std::string toUtf8(const std::wstring& value) {
    if (value.empty()) return {};
    int bytes = WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<size_t>(bytes), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), out.data(), bytes, nullptr, nullptr);
    return out;
}

std::wstring fromUtf8(const std::string& value) {
    if (value.empty()) return {};
    int chars = MultiByteToWideChar(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), nullptr, 0);
    std::wstring out(static_cast<size_t>(chars), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), out.data(), chars);
    return out;
}

std::wstring readFile(const std::wstring& path) {
    std::ifstream stream(std::filesystem::path(path), std::ios::binary);
    if (!stream) return {};
    std::string bytes((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
    return fromUtf8(bytes);
}

bool writeAtomic(const std::wstring& path, const std::wstring& value) {
    const std::wstring temp = path + L".tmp";
    {
        std::ofstream stream(std::filesystem::path(temp), std::ios::binary | std::ios::trunc);
        if (!stream) return false;
        const std::string bytes = toUtf8(value);
        stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        stream.flush();
        if (!stream) return false;
    }
    return MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
}

size_t valueStart(const std::wstring& json, const std::wstring& key) {
    const std::wstring token = L"\"" + key + L"\"";
    size_t pos = json.find(token);
    if (pos == std::wstring::npos) return pos;
    pos = json.find(L':', pos + token.size());
    if (pos == std::wstring::npos) return pos;
    do { ++pos; } while (pos < json.size() && iswspace(json[pos]));
    return pos;
}

std::wstring getString(const std::wstring& json, const std::wstring& key, const std::wstring& fallback = L"") {
    size_t pos = valueStart(json, key);
    if (pos == std::wstring::npos || pos >= json.size() || json[pos] != L'"') return fallback;
    std::wstring result;
    for (++pos; pos < json.size(); ++pos) {
        wchar_t c = json[pos];
        if (c == L'"') return result;
        if (c == L'\\' && pos + 1 < json.size()) {
            wchar_t next = json[++pos];
            if (next == L'n') result += L'\n';
            else if (next == L'r') result += L'\r';
            else if (next == L't') result += L'\t';
            else result += next;
        } else result += c;
    }
    return fallback;
}

uint64_t getUInt(const std::wstring& json, const std::wstring& key, uint64_t fallback = 0) {
    size_t pos = valueStart(json, key);
    if (pos == std::wstring::npos) return fallback;
    wchar_t* end = nullptr;
    const uint64_t value = std::wcstoull(json.c_str() + pos, &end, 10);
    return end == json.c_str() + pos ? fallback : value;
}

bool getBool(const std::wstring& json, const std::wstring& key, bool fallback = false) {
    size_t pos = valueStart(json, key);
    if (pos == std::wstring::npos) return fallback;
    if (json.compare(pos, 4, L"true") == 0) return true;
    if (json.compare(pos, 5, L"false") == 0) return false;
    return fallback;
}

std::set<std::wstring> getStringSet(const std::wstring& json, const std::wstring& key) {
    std::set<std::wstring> result;
    size_t pos = valueStart(json, key);
    if (pos == std::wstring::npos || pos >= json.size() || json[pos] != L'[') return result;
    size_t end = json.find(L']', pos);
    if (end == std::wstring::npos) return result;
    while ((pos = json.find(L'"', pos + 1)) != std::wstring::npos && pos < end) {
        size_t close = json.find(L'"', pos + 1);
        if (close == std::wstring::npos || close > end) break;
        result.insert(json.substr(pos + 1, close - pos - 1));
        pos = close;
    }
    return result;
}

std::vector<std::wstring> getStringVector(const std::wstring& json, const std::wstring& key) {
    std::vector<std::wstring> result;
    size_t pos = valueStart(json, key);
    if (pos == std::wstring::npos || pos >= json.size() || json[pos] != L'[') return result;
    const size_t end = json.find(L']', pos);
    if (end == std::wstring::npos) return result;
    while ((pos = json.find(L'"', pos + 1)) != std::wstring::npos && pos < end) {
        const size_t close = json.find(L'"', pos + 1);
        if (close == std::wstring::npos || close > end) break;
        result.push_back(json.substr(pos + 1, close - pos - 1));
        pos = close;
    }
    return result;
}

std::wstring factionSuffix(Faction faction) {
    return faction == Faction::VonNeumann ? L"汪" : faction == Faction::Neutral ? L"呜" : L"喵";
}
bool isDefaultSuffix(const std::wstring& suffix) {
    return suffix == L"喵" || suffix == L"汪" || suffix == L"呜";
}

std::vector<uint64_t> getUIntVector(const std::wstring& json, const std::wstring& key) {
    std::vector<uint64_t> result;
    size_t pos = valueStart(json, key);
    if (pos == std::wstring::npos || pos >= json.size() || json[pos] != L'[') return result;
    const size_t end = json.find(L']', pos);
    if (end == std::wstring::npos) return result;
    ++pos;
    while (pos < end) {
        while (pos < end && !iswdigit(json[pos])) ++pos;
        if (pos >= end) break;
        wchar_t* stop = nullptr;
        const uint64_t value = std::wcstoull(json.c_str() + pos, &stop, 10);
        if (stop == json.c_str() + pos) break;
        result.push_back(value);
        pos = static_cast<size_t>(stop - json.c_str());
    }
    return result;
}

std::wstring boolJson(bool value) { return value ? L"true" : L"false"; }
std::wstring cadenceJson(Cadence value) { return value == Cadence::More ? L"more" : value == Cadence::Random ? L"random" : L"normal"; }
Cadence parseCadence(const std::wstring& value) { return value == L"more" ? Cadence::More : value == L"random" ? Cadence::Random : Cadence::Normal; }

std::wstring styleJson(const Style& style) {
    return L"{\"suffix\":\"" + jsonEscape(style.suffix) + L"\",\"repeat\":" + std::to_wstring(style.repeat) +
           L",\"repeatMode\":\"" + (style.randomRepeat ? L"random" : L"fixed") + L"\",\"probability\":" +
           std::to_wstring(style.probability) + L",\"position\":\"" +
           (style.beforePunctuation ? L"before" : L"after") + L"\",\"cadence\":\"" + cadenceJson(style.cadence) + L"\",\"dedupe\":" + boolJson(style.avoidDuplicates) + L"}";
}

Style parseStyle(const std::wstring& json, const Style& fallback = Style{}) {
    Style style = fallback;
    style.suffix = Engine::normalizeSuffix(getString(json, L"suffix", style.suffix));
    style.repeat = std::clamp(static_cast<int>(getUInt(json, L"repeat", style.repeat)), 1, 5);
    style.randomRepeat = getString(json, L"repeatMode", style.randomRepeat ? L"random" : L"fixed") == L"random";
    style.probability = std::clamp(static_cast<int>(getUInt(json, L"probability", style.probability)), 0, 100);
    const auto savedCadence=getString(json,L"cadence");
    style.beforePunctuation = true;
    style.cadence = parseCadence(savedCadence);
    style.avoidDuplicates = getBool(json, L"dedupe", style.avoidDuplicates);
    return style;
}

} // namespace

std::wstring jsonEscape(const std::wstring& value) {
    std::wstring out;
    out.reserve(value.size() + 8);
    for (wchar_t c : value) {
        if (c == L'"' || c == L'\\') { out += L'\\'; out += c; }
        else if (c == L'\n') out += L"\\n";
        else if (c == L'\r') out += L"\\r";
        else if (c == L'\t') out += L"\\t";
        else if (c >= 0 && c < 0x20) out += L' ';
        else out += c;
    }
    return out;
}

std::wstring AppState::dataDirectory() const {
    PWSTR path = nullptr;
    std::wstring result = L".";
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_CREATE, nullptr, &path))) {
        result = std::wstring(path) + L"\\DreamWalk\\MeowProtocol\\v0.1";
        CoTaskMemFree(path);
    }
    std::filesystem::create_directories(result);
    return result;
}

void AppState::load() {
    const auto dir = dataDirectory();
    const auto settings = readFile(dir + L"\\settings.json");
    appRules=getStringVector(readFile(dir+L"\\input-apps.json"),L"rules");
    integrationEnabled = getBool(settings, L"integrationEnabled", false);
    globalEnabled = getBool(settings,L"globalEnabled",integrationEnabled);
    const auto mode = getString(settings, L"inputMode", L"hybrid");
    inputMode = mode == L"off" ? InputMode::Off : mode == L"basic" ? InputMode::Basic : InputMode::Hybrid;
    paused = getBool(settings, L"paused", false);
    programmingMode = getBool(settings, L"programmingMode", false);
    closeToTray = getBool(settings, L"closeToTray", true);
    HKEY startupKey{};
    startWithWindows = false;
    if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",0,KEY_QUERY_VALUE,&startupKey)==ERROR_SUCCESS){
        DWORD kind=0,bytes=0;
        startWithWindows=RegQueryValueExW(startupKey,L"MeowProtocol",nullptr,&kind,nullptr,&bytes)==ERROR_SUCCESS&&kind==REG_SZ&&bytes>sizeof(wchar_t);
        RegCloseKey(startupKey);
    }
    reducedMotion = getBool(settings, L"reducedMotion", false);
    protectCode = getBool(settings, L"protectCode", true);
    protectSpecial = getBool(settings, L"protectSpecial", true);
    communityAccepted = getBool(settings, L"communityAccepted", false);

    const auto profile = readFile(dir + L"\\profile.json");
    factionChosen=getBool(profile,L"factionChosen",!profile.empty());
    const auto factionValue = getString(profile, L"faction", L"turing");
    faction = factionValue == L"von" ? Faction::VonNeumann : factionValue == L"neutral" ? Faction::Neutral : Faction::Turing;
    conversions = getUInt(profile, L"conversions");
    generatedSuffixes = getUInt(profile, L"generatedSuffixes");
    turingMeows = getUInt(profile, L"turingMeows", generatedSuffixes);
    neutralConversions = getUInt(profile, L"neutralConversions");
    exploration = getUInt(profile, L"exploration");
    exploredStyles = getStringSet(profile, L"exploredStyles");
    exploredRoutes = getStringSet(profile, L"exploredRoutes");
    factionSwitches = getStringVector(profile, L"factionSwitches");
    protectedLines = getUInt(profile, L"protectedLines");
    hotkeyUses = getUInt(profile, L"hotkeyUses");
    turingConversions = getUInt(profile, L"turingConversions");
    vonConversions = getUInt(profile, L"vonConversions");
    meowPower = static_cast<int>(getUInt(profile, L"meowPower"));
    nickname = getString(profile, L"nickname", L"喵友");
    signature = getString(profile, L"signature");
    const auto profileVersion = getUInt(profile, L"version", 1);
    hair = static_cast<int>(getUInt(profile, L"hair", 100000));
    styleCustomized = getBool(profile, L"styleCustomized", !profile.empty());
    hairSacrifices = getUInt(profile, L"hairSacrifices");
    hairSacrificeWindowStart = getUInt(profile, L"hairSacrificeWindowStart");
    hairSacrificeWindowCount = getUInt(profile, L"hairSacrificeWindowCount");
    if (!profile.empty() && profileVersion < 2) hair = std::min(100000, hair * 10);
    visitedTuring = getBool(profile, L"visitedTuring", true);
    visitedVon = getBool(profile, L"visitedVon", false);
    const auto legacyAchievementFile = readFile(dir + L"\\achievements.json");
    const auto legacyUnlocked = getStringSet(legacyAchievementFile, L"unlocked");
    const auto legacyRecent = getStringVector(legacyAchievementFile, L"recent");
    bool anyFactionFile = false;
    for (const auto factionKey : {std::wstring(L"turing"), std::wstring(L"von"), std::wstring(L"neutral")}) {
        const auto path = dir + L"\\achievements-" + factionKey + L".json";
        if (!std::filesystem::exists(path)) continue;
        const auto file = readFile(path);
        const auto unlocked = getStringSet(file, L"unlocked");
        const auto times = getUIntVector(file, L"times");
        size_t timeIndex = 0;
        for (const auto& id : unlocked) {
            if (timeIndex < times.size()) factionAchievementTimes[factionKey][id] = times[timeIndex];
            ++timeIndex;
        }
        factionAchievements[factionKey] = unlocked;
        factionRecentAchievements[factionKey] = getStringVector(file, L"recent");
        anyFactionFile = true;
    }
    if (!anyFactionFile) {
        for (const auto& factionKey : {std::wstring(L"turing"), std::wstring(L"von"), std::wstring(L"neutral")}) {
            factionAchievements[factionKey] = legacyUnlocked;
            factionRecentAchievements[factionKey] = legacyRecent;
        }
    }
    achievements = factionAchievements[factionId()];
    recentAchievements = factionRecentAchievements[factionId()];
    achievementTimes = factionAchievementTimes[factionId()];
    const auto styles = readFile(dir + L"\\styles.json");
    style = parseStyle(styles, style);
    activePreset = getString(styles, L"activePreset");
    if (!styleCustomized && activePreset.empty() && style.suffix == L"喵" && faction != Faction::Turing) style.suffix = factionSuffix(faction);
    presets.clear();
    size_t arrayPos = styles.find(L"\"presets\"");
    if (arrayPos != std::wstring::npos) {
        size_t pos = styles.find(L'[', arrayPos);
        const size_t arrayEnd = styles.find(L']', pos);
        while (pos != std::wstring::npos && pos < arrayEnd) {
            size_t open = styles.find(L'{', pos + 1);
            if (open == std::wstring::npos || open >= arrayEnd) break;
            size_t close = styles.find(L'}', open);
            if (close == std::wstring::npos || close > arrayEnd) break;
            std::wstring object = styles.substr(open, close - open + 1);
            Preset preset{getString(object, L"id"), getString(object, L"name"), parseStyle(object, style)};
            if (!preset.id.empty() && !preset.name.empty()) presets.push_back(std::move(preset));
            pos = close;
        }
    }
}

void AppState::saveAll() const {
    const auto dir = dataDirectory();
    const std::wstring settings = L"{\n  \"version\":2,\n  \"inputMode\":\"" + inputModeId() +
        L"\",\n  \"integrationEnabled\":" + boolJson(integrationEnabled) +
        L",\n  \"paused\":" + boolJson(paused) + L",\n  \"programmingMode\":" + boolJson(programmingMode) +
        L",\n  \"closeToTray\":" + boolJson(closeToTray) + L",\n  \"startWithWindows\":" + boolJson(startWithWindows) +
        L",\n  \"reducedMotion\":" + boolJson(reducedMotion) + L",\n  \"protectCode\":" + boolJson(protectCode) +
        L",\n  \"protectSpecial\":" + boolJson(protectSpecial) +
        L",\n  \"communityAccepted\":" + boolJson(communityAccepted) + L"\n}\n";
    auto persistedSettings=settings;persistedSettings.insert(persistedSettings.rfind(L'}'),L",\n \"globalEnabled\":"+boolJson(globalEnabled)+L"\n");
    writeAtomic(dir + L"\\settings.json", persistedSettings);
    std::wstring rules=L"{\"version\":1,\"rules\":[";
    for(size_t i=0;i<appRules.size();++i){if(i)rules+=L',';rules+=L"\""+jsonEscape(appRules[i])+L"\"";}
    writeAtomic(dir+L"\\input-apps.json",rules+L"]}");
    const std::wstring inputModeState = L"{\n  \"version\":1,\n  \"mode\":\"" + inputModeId() +
        L"\",\n  \"routingRevision\":1,\n  \"updatedBy\":\"desktop\"\n}\n";
    writeAtomic(dir + L"\\input-mode.json", inputModeState);
    const std::wstring profile = L"{\n  \"version\":2,\n  \"nickname\":\"" + jsonEscape(nickname) +
        L"\",\n  \"signature\":\"" + jsonEscape(signature) + L"\",\n  \"faction\":\"" + factionId() + L"\",\n  \"conversions\":" +
        std::to_wstring(conversions) + L",\n  \"generatedSuffixes\":" + std::to_wstring(generatedSuffixes) +
        L",\n  \"protectedLines\":" + std::to_wstring(protectedLines) + L",\n  \"hotkeyUses\":" +
        std::to_wstring(hotkeyUses) + L",\n  \"turingConversions\":" + std::to_wstring(turingConversions) +
        L",\n  \"vonConversions\":" + std::to_wstring(vonConversions) + L",\n  \"meowPower\":" + std::to_wstring(meowPower) +
        L",\n  \"hair\":" + std::to_wstring(hair) + L",\n  \"visitedTuring\":" + boolJson(visitedTuring) +
        L",\n  \"visitedVon\":" + boolJson(visitedVon) + L"\n}\n";
    auto extendedProfile = profile;
    const auto endProfile = extendedProfile.rfind(L'}');
    std::wstring extras = L",\n  \"turingMeows\":" + std::to_wstring(turingMeows) +
        L",\n  \"hairSacrifices\":" + std::to_wstring(hairSacrifices) +
        L",\n  \"styleCustomized\":" + boolJson(styleCustomized) +
        L",\n  \"hairSacrificeWindowStart\":" + std::to_wstring(hairSacrificeWindowStart) +
        L",\n  \"hairSacrificeWindowCount\":" + std::to_wstring(hairSacrificeWindowCount) +
        L",\n  \"factionChosen\":" + boolJson(factionChosen) +
        L",\n  \"neutralConversions\":" + std::to_wstring(neutralConversions) +
        L",\n  \"exploration\":" + std::to_wstring(exploration);
    for (const auto& entry : {std::pair{L"exploredStyles", &exploredStyles}, std::pair{L"exploredRoutes", &exploredRoutes}}) {
        extras += L",\n  \"" + std::wstring(entry.first) + L"\":[";
        bool separator = false;
        for (const auto& value : *entry.second) { if (separator) extras += L','; separator = true; extras += L"\"" + jsonEscape(value) + L"\""; }
        extras += L"]";
    }
    extras += L",\n  \"factionSwitches\":[";
    for (size_t i=0;i<factionSwitches.size();++i){if(i)extras+=L',';extras+=L"\""+jsonEscape(factionSwitches[i])+L"\"";}
    extras += L"]";
    if (endProfile != std::wstring::npos) extendedProfile.insert(endProfile, extras);
    writeAtomic(dir + L"\\profile.json", extendedProfile);
    auto jsonSet = [](const std::set<std::wstring>& values) {
        std::wstring out = L"[";
        bool first = true;
        for (const auto& id : values) { if (!first) out += L','; first = false; out += L"\"" + jsonEscape(id) + L"\""; }
        return out + L"]";
    };
    auto jsonVector = [](const std::vector<std::wstring>& values) {
        std::wstring out = L"[";
        for (size_t i = 0; i < values.size(); ++i) { if (i) out += L','; out += L"\"" + jsonEscape(values[i]) + L"\""; }
        return out + L"]";
    };
    auto allAchievements = factionAchievements;
    auto allRecent = factionRecentAchievements;
    auto allTimes = factionAchievementTimes;
    allAchievements[factionId()] = achievements;
    allRecent[factionId()] = recentAchievements;
    allTimes[factionId()] = achievementTimes;
    for (const auto key : {std::wstring(L"turing"), std::wstring(L"von"), std::wstring(L"neutral")}) {
        std::wstring timeJson = L"[";
        bool firstTime = true;
        for (const auto& id : allAchievements[key]) {
            if (!firstTime) timeJson += L',';
            firstTime = false;
            const auto found = allTimes[key].find(id);
            timeJson += std::to_wstring(found == allTimes[key].end() ? 0 : found->second);
        }
        timeJson += L"]";
        const std::wstring json = L"{\n  \"version\":3,\n  \"faction\":\"" + key +
            L"\",\n  \"unlocked\":" + jsonSet(allAchievements[key]) +
            L",\n  \"recent\":" + jsonVector(allRecent[key]) +
            L",\n  \"times\":" + timeJson + L"\n}\n";
        writeAtomic(dir + L"\\achievements-" + key + L".json", json);
    }
    const std::wstring achievementJson = L"{\n  \"version\":3,\n  \"unlocked\":" + jsonSet(achievements) +
        L",\n  \"recent\":" + jsonVector(recentAchievements) + L"\n}\n";
    writeAtomic(dir + L"\\achievements.json", achievementJson);
    std::wstring styles = L"{\n  \"version\":2,\n  \"activePreset\":\"" + jsonEscape(activePreset) + L"\",\n  \"suffix\":\"" + jsonEscape(style.suffix) + L"\",\n  \"repeat\":" + std::to_wstring(style.repeat) + L",\n  \"repeatMode\":\"" + (style.randomRepeat ? L"random" : L"fixed") + L"\",\n  \"probability\":" + std::to_wstring(style.probability) + L",\n  \"position\":\"" + (style.beforePunctuation ? L"before" : L"after") + L"\",\n  \"cadence\":\"" + cadenceJson(style.cadence) + L"\",\n  \"dedupe\":" + boolJson(style.avoidDuplicates) + L",\n  \"presets\":[";
    for (size_t i = 0; i < presets.size(); ++i) {
        if (i) styles += L',';
        styles += L"{\"id\":\"" + jsonEscape(presets[i].id) + L"\",\"name\":\"" + jsonEscape(presets[i].name) + L"\",";
        const auto body = styleJson(presets[i].style);
        styles += body.substr(1);
    }
    styles += L"]\n}\n";
    writeAtomic(dir + L"\\styles.json", styles);
}

void AppState::unlock(const std::wstring& id) {
    if (!achievements.insert(id).second) return;
    factionAchievements[factionId()] = achievements;
    achievementTimes[id] = static_cast<uint64_t>(std::time(nullptr));
    factionAchievementTimes[factionId()][id] = achievementTimes[id];
    recentAchievements.insert(recentAchievements.begin(), id);
    if (recentAchievements.size() > 12) recentAchievements.resize(12);
    factionRecentAchievements[factionId()] = recentAchievements;
}
bool AppState::unlocked(const std::wstring& id) const { return achievements.contains(id); }

void AppState::record(const Result& result, const std::wstring& transientText) {
    if (result.convertedSentences > 0) unlock(L"hello_meow");
    conversions += static_cast<uint64_t>(result.convertedSentences);
    generatedSuffixes += static_cast<uint64_t>(result.generatedSuffixes);
    if (faction == Faction::Turing) turingMeows += static_cast<uint64_t>(result.generatedSuffixes);
    if (faction == Faction::Neutral && result.convertedSentences > 0) {
        neutralConversions += result.convertedSentences;
        exploration += result.convertedSentences;
        if (exploredStyles.insert(style.suffix).second) exploration += 5;
        if (exploredRoutes.insert(inputModeId()).second) exploration += 10;
        if (exploration >= 100) unlock(L"free_observer");
        if (exploredRoutes.size() == 3) unlock(L"three_routes");
    }
    protectedLines += static_cast<uint64_t>(result.protectedLines);
    if (conversions >= 10) unlock(L"first_step");
    if (conversions >= 100) unlock(L"hundred_sentences");
    if (conversions >= 1000) unlock(L"thousand_sentences");
    if (turingMeows >= 1024) unlock(L"meow_1024");
    if (turingMeows >= 10000) unlock(L"meow_endless");
    if (generatedSuffixes >= 5000) unlock(L"meow_5000");
    if (generatedSuffixes >= 50000) unlock(L"meow_50000");
    if (protectedLines >= 100) unlock(L"code_guardian");
    if (result.protectedLines) unlock(L"last_sanity");
    if (style.suffix != L"喵") unlock(L"beyond_meow");
    if (transientText.find(L"Hello World") != std::wstring::npos || transientText.find(L"Hello, World") != std::wstring::npos) unlock(L"hello_world");
    if (transientText.find(L"404") != std::wstring::npos) unlock(L"not_found");
    if (transientText.find(L"树莓") != std::wstring::npos) unlock(L"raspberry");
    if (transientText == L"010101" || transientText.find(L"二进制") != std::wstring::npos) unlock(L"binary_life");
    if (faction == Faction::Turing) { meowPower += result.convertedSentences; turingConversions += result.convertedSentences; if (turingConversions >= 100) unlock(L"turing_forever"); if (turingConversions >= 500) unlock(L"turing_500"); }
    if (faction == Faction::VonNeumann) {
        if (hair > 0) hair = std::max(0, hair - result.convertedSentences);
        vonConversions += result.convertedSentences;
        if (vonConversions >= 5000) unlock(L"von_5000");
    }
    if (faction == Faction::Neutral && exploration >= 500) unlock(L"deep_observer");
    if (meowPower >= 100) unlock(L"power_awaken");
    if (meowPower >= 1024) unlock(L"meow_civilization");
    if (hair <= 80000) unlock(L"hair_warning");
    if (hair <= 0) unlock(L"no_hair");
    if (faction == Faction::VonNeumann && vonConversions >= 1024) unlock(L"eternal_code");
    if (hair == 1) unlock(L"last_hair");
    if (faction == Faction::Neutral && neutralConversions >= 10) unlock(L"absolute_neutral");
    if (turingConversions >= 100 && vonConversions >= 100) unlock(L"dual_master");
    if (turingConversions >= 500 && vonConversions >= 500) unlock(L"dual_500");
}

void AppState::recordReverse() { unlock(L"reject_meow"); }
void AppState::recordHotkey() {
    if (++hotkeyUses >= 50) unlock(L"keyboard_master");
    if (hotkeyUses >= 200) unlock(L"hotkey_200");
}
int AppState::switchesRemaining() const {
    const auto now = std::time(nullptr); std::tm local{}; localtime_s(&local, &now);
    wchar_t today[16]{}; wcsftime(today, 16, L"%Y-%m-%d", &local);
    int dayCount=0, rollingCount=0;
    for(const auto& entry:factionSwitches){
        const auto split=entry.find(L'|'); if(split==std::wstring::npos)continue;
        const auto stamp=std::wcstoll(entry.c_str(),nullptr,10);
        if(stamp>now-86400 && stamp<=now)++rollingCount;
        if(entry.compare(split+1,10,today)==0)++dayCount;
    }
    return std::max(0,3-std::max(dayCount,rollingCount));
}
void AppState::selectFaction(Faction value) {
    const auto syncCurrent = [&] {
        factionAchievements[factionId()] = achievements;
        factionRecentAchievements[factionId()] = recentAchievements;
        factionAchievementTimes[factionId()] = achievementTimes;
    };
    const auto loadCurrent = [&] {
        achievements = factionAchievements[factionId()];
        recentAchievements = factionRecentAchievements[factionId()];
        achievementTimes = factionAchievementTimes[factionId()];
    };
    if (!factionChosen) {
        const bool followsDefault = !styleCustomized && activePreset.empty() && style.suffix == factionSuffix(faction);
        if (value != faction) {
            syncCurrent();
            faction = value;
            loadCurrent();
        }
        if (followsDefault) style.suffix = factionSuffix(faction);
        factionChosen = true;
        if (value == Faction::VonNeumann) { visitedVon = true; unlock(L"plaid_heir"); }
        if (value == Faction::Turing) { visitedTuring = true; unlock(L"turing_blessing"); }
        if (visitedTuring && visitedVon) unlock(L"two_sides");
        return;
    }
    if (value == faction) return;
    if (switchesRemaining() <= 0) return;
    const auto now = std::time(nullptr); std::tm local{}; localtime_s(&local, &now);
    wchar_t date[40]{}; wcsftime(date, 40, L"%Y-%m-%d %z", &local);
    auto entry = std::to_wstring(now) + L"|" + date + L"|" + factionId() + L"|";
    const bool followsDefault = !styleCustomized && activePreset.empty() && style.suffix == factionSuffix(faction);
    syncCurrent();
    faction = value;
    loadCurrent();
    if (followsDefault) style.suffix = factionSuffix(faction);
    entry += factionId();
    factionSwitches.push_back(entry);
    while (!factionSwitches.empty() && (factionSwitches.size() > 100 || std::wcstoll(factionSwitches.front().c_str(), nullptr, 10) < now - 90 * 86400))
        factionSwitches.erase(factionSwitches.begin());
    if (value == Faction::Turing) { visitedTuring = true; unlock(L"turing_blessing"); }
    if (value == Faction::VonNeumann) { visitedVon = true; unlock(L"plaid_heir"); }
    if (visitedTuring && visitedVon) unlock(L"two_sides");
    if (factionSwitches.size() >= 10) unlock(L"faction_veteran");
}
bool AppState::sacrificeHair(int amount) {
    if (faction != Faction::VonNeumann || amount != 1) return false;
    constexpr uint64_t windowSeconds = 60;
    constexpr uint64_t limit = 10;
    const uint64_t now = static_cast<uint64_t>(std::time(nullptr));
    if (hairSacrificeWindowStart == 0 || now < hairSacrificeWindowStart ||
        now - hairSacrificeWindowStart >= windowSeconds) {
        hairSacrificeWindowStart = now;
        hairSacrificeWindowCount = 0;
    }
    if (hairSacrificeWindowCount >= limit) return false;
    ++hairSacrificeWindowCount;
    ++hairSacrifices;
    hair = std::max(-9999, hair - 1);
    unlock(L"hair_sacrificer");
    if (hairSacrifices >= 100) unlock(L"hair_sacrifice_100");
    if (hair <= 80000) unlock(L"hair_warning");
    if (hair == 1) unlock(L"last_hair");
    if (hair <= 0) unlock(L"no_hair");
    if (hair < 0) unlock(L"hair_debt");
    return true;
}
std::wstring AppState::factionId() const { return faction == Faction::VonNeumann ? L"von" : faction == Faction::Neutral ? L"neutral" : L"turing"; }
std::wstring AppState::inputModeId() const { return inputMode == InputMode::Off ? L"off" : inputMode == InputMode::Basic ? L"basic" : L"hybrid"; }

std::wstring AppState::stateJson(const std::wstring& status, const std::wstring& diagnostic) const {
    auto jsonSet = [](const std::set<std::wstring>& values) {
        std::wstring out = L"[";
        bool first = true;
        for (const auto& id : values) { if (!first) out += L','; first = false; out += L"\"" + jsonEscape(id) + L"\""; }
        return out + L"]";
    };
    auto jsonVector = [](const std::vector<std::wstring>& values) {
        std::wstring out = L"[";
        for (size_t i = 0; i < values.size(); ++i) { if (i) out += L','; out += L"\"" + jsonEscape(values[i]) + L"\""; }
        return out + L"]";
    };
    auto allAchievements = factionAchievements;
    auto allRecent = factionRecentAchievements;
    auto allTimes = factionAchievementTimes;
    allAchievements[factionId()] = achievements;
    allRecent[factionId()] = recentAchievements;
    allTimes[factionId()] = achievementTimes;
    auto jsonTimes = [](const std::map<std::wstring, uint64_t>& times) {
        std::wstring out = L"{";
        bool first = true;
        for (const auto& [id, stamp] : times) {
            if (!first) out += L',';
            first = false;
            out += L"\"" + jsonEscape(id) + L"\":" + std::to_wstring(stamp);
        }
        return out + L"}";
    };
    std::wstring factionAchievementsJson = L"{";
    std::wstring factionRecentJson = L"{";
    std::wstring factionTimesJson = L"{";
    bool firstFaction = true;
    for (const auto key : {std::wstring(L"turing"), std::wstring(L"von"), std::wstring(L"neutral")}) {
        if (!firstFaction) { factionAchievementsJson += L','; factionRecentJson += L','; factionTimesJson += L','; }
        firstFaction = false;
        factionAchievementsJson += L"\"" + key + L"\":" + jsonSet(allAchievements[key]);
        factionRecentJson += L"\"" + key + L"\":" + jsonVector(allRecent[key]);
        factionTimesJson += L"\"" + key + L"\":" + jsonTimes(allTimes[key]);
    }
    factionAchievementsJson += L"}";
    factionRecentJson += L"}";
    factionTimesJson += L"}";

    std::wstring unlockedJson = L"["; bool first = true;
    for (const auto& id : achievements) { if (!first) unlockedJson += L','; first = false; unlockedJson += L"\"" + jsonEscape(id) + L"\""; }
    unlockedJson += L"]";
    std::wstring recentJson = L"[";
    for (size_t i = 0; i < recentAchievements.size(); ++i) {
        if (i) recentJson += L',';
        recentJson += L"\"" + jsonEscape(recentAchievements[i]) + L"\"";
    }
    recentJson += L"]";
    std::wstring presetJson = L"[";
    for (size_t i = 0; i < presets.size(); ++i) { if (i) presetJson += L','; presetJson += L"{\"id\":\"" + jsonEscape(presets[i].id) + L"\",\"name\":\"" + jsonEscape(presets[i].name) + L"\",\"active\":" + boolJson(presets[i].id == activePreset) + L"}"; }
    presetJson += L"]";
    wchar_t imeRoot[MAX_PATH]{}; DWORD imeBytes=sizeof(imeRoot);
    wchar_t activeTsf[MAX_PATH]{}; DWORD tsfBytes=sizeof(activeTsf);
    const bool hasRoot=RegGetValueW(HKEY_LOCAL_MACHINE,L"Software\\DreamWalk\\MeowProtocol\\Input",L"WeaselRoot",RRF_RT_REG_SZ,nullptr,imeRoot,&imeBytes)==ERROR_SUCCESS;
    const bool hasActive=RegGetValueW(HKEY_LOCAL_MACHINE,L"Software\\DreamWalk\\MeowProtocol\\Input",L"ActiveTsf",RRF_RT_REG_SZ,nullptr,activeTsf,&tsfBytes)==ERROR_SUCCESS;
    const bool imeAvailable=hasRoot && std::filesystem::exists(hasActive ? std::filesystem::path(activeTsf) : std::filesystem::path(imeRoot)/L"meow-tsf.dll");
    return L"{\"imeAvailable\":" + boolJson(imeAvailable) + L",\"switchesRemaining\":" + std::to_wstring(switchesRemaining()) + L",\"factionChosen\":" + boolJson(factionChosen) + L",\"faction\":\"" + factionId() + L"\",\"inputMode\":\"" + inputModeId() +
        L"\",\"style\":" + styleJson(style) +
        L",\"stats\":{\"conversions\":" + std::to_wstring(conversions) + L",\"suffixes\":" + std::to_wstring(generatedSuffixes) +
        L",\"protected\":" + std::to_wstring(protectedLines) + L",\"hotkeys\":" + std::to_wstring(hotkeyUses) +
        L",\"turingConversions\":" + std::to_wstring(turingConversions) + L",\"vonConversions\":" + std::to_wstring(vonConversions) +
        L"},\"factionStats\":{\"turingMeows\":" + std::to_wstring(turingMeows) + L",\"neutralConversions\":" + std::to_wstring(neutralConversions) +
        L",\"exploration\":" + std::to_wstring(exploration) + L"},\"profile\":{\"nickname\":\"" + jsonEscape(nickname) + L"\",\"signature\":\"" + jsonEscape(signature) +
        L"\",\"meowPower\":" + std::to_wstring(meowPower) + L",\"hair\":" + std::to_wstring(hair) + L",\"hairSacrifices\":" + std::to_wstring(hairSacrifices) +
        L",\"hairSacrificeWindowStart\":" + std::to_wstring(hairSacrificeWindowStart) +
        L",\"hairSacrificeWindowCount\":" + std::to_wstring(hairSacrificeWindowCount) +
        L",\"hairSacrificeLimit\":10,\"hairSacrificeWindowSeconds\":60" +
        L"},\"factionAchievements\":" + factionAchievementsJson + L",\"factionRecent\":" + factionRecentJson +
        L",\"factionAchievementTimes\":" + factionTimesJson + L",\"achievementTimes\":" + jsonTimes(achievementTimes) +
        L",\"achievements\":" + unlockedJson + L",\"recentAchievements\":" + recentJson + L",\"presets\":" + presetJson +
        L",\"integration\":{\"enabled\":" + boolJson(globalEnabled) + L",\"paused\":" + boolJson(paused) +
        L",\"programmingMode\":" + boolJson(programmingMode) + L",\"status\":\"" + jsonEscape(status) +
        L"\",\"diagnostic\":\"" + jsonEscape(diagnostic) + L"\"},\"settings\":{\"closeToTray\":" + boolJson(closeToTray) +
        L",\"startup\":" + boolJson(startWithWindows) + L",\"reducedMotion\":" + boolJson(reducedMotion) +
        L"},\"communityAccepted\":" + boolJson(communityAccepted) +
        L",\"safety\":{\"code\":" + boolJson(protectCode) + L",\"special\":" + boolJson(protectSpecial) + L"}}";
}

} // namespace meow
