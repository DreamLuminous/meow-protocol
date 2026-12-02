#pragma once

#include "meow_core.hpp"

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace meow {

enum class Faction { Turing, VonNeumann, Neutral };
enum class InputMode { Off, Basic, Hybrid };

struct Preset {
    std::wstring id;
    std::wstring name;
    Style style;
};

struct AppState {
    Style style;
    Faction faction = Faction::Turing;
    InputMode inputMode = InputMode::Hybrid;
    bool integrationEnabled = false;
    bool globalEnabled = false;
    bool paused = false;
    bool programmingMode = false;
    bool closeToTray = true;
    bool startWithWindows = false;
    bool reducedMotion = false;
    bool protectCode = true;
    bool protectSpecial = true;
    bool communityAccepted = false;
    std::wstring nickname = L"喵友";
    std::wstring signature;
    uint64_t conversions = 0;
    uint64_t generatedSuffixes = 0;
    uint64_t protectedLines = 0;
    uint64_t hotkeyUses = 0;
    uint64_t turingConversions = 0;
    uint64_t vonConversions = 0;
    int meowPower = 0;
    int hair = 100000;
    bool styleCustomized = false;
    uint64_t hairSacrifices = 0;
    uint64_t hairSacrificeWindowStart = 0;
    uint64_t hairSacrificeWindowCount = 0;
    uint64_t turingMeows = 0;
    uint64_t neutralConversions = 0;
    uint64_t exploration = 0;
    std::set<std::wstring> exploredStyles;
    std::set<std::wstring> exploredRoutes;
    std::vector<std::wstring> factionSwitches;
    bool factionChosen=false;
    std::vector<std::wstring> appRules;
    int switchesRemaining() const;
    bool visitedTuring = true;
    bool visitedVon = false;
    // 三派各自保存成就；achievements / recentAchievements 是当前派的视图。
    std::map<std::wstring, std::set<std::wstring>> factionAchievements;
    std::map<std::wstring, std::vector<std::wstring>> factionRecentAchievements;
    std::map<std::wstring, std::map<std::wstring, uint64_t>> factionAchievementTimes;
    std::set<std::wstring> achievements;
    std::vector<std::wstring> recentAchievements;
    std::map<std::wstring, uint64_t> achievementTimes;
    std::vector<Preset> presets;
    std::wstring activePreset;

    void load();
    void saveAll() const;
    void record(const Result& result, const std::wstring& transientText = L"");
    void recordReverse();
    void recordHotkey();
    void selectFaction(Faction value);
    bool sacrificeHair(int amount);
    void unlock(const std::wstring& id);
    bool unlocked(const std::wstring& id) const;
    std::wstring dataDirectory() const;
    std::wstring factionId() const;
    std::wstring inputModeId() const;
    std::wstring stateJson(const std::wstring& integrationStatus,
                           const std::wstring& diagnostic) const;
};

std::wstring jsonEscape(const std::wstring& value);

} // namespace meow
