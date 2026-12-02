#include "meow_core.hpp"
#include "app_state.hpp"
#include "private_cipher.hpp"
#include "replacement_history.hpp"
#include "public_codec.hpp"
#include "profile_transfer.hpp"
#include <Windows.h>
#include <filesystem>
#include <fstream>

#include <iostream>

using meow::Engine;
using meow::Style;

int main() {
    int failed = 0;
    auto check = [&](bool value, const char* name) {
        if (!value) { std::cerr << "FAILED: " << name << '\n'; ++failed; }
    };

    Engine engine(42);
    wchar_t tempRoot[MAX_PATH]{};GetTempPathW(MAX_PATH,tempRoot);
    const auto historyDirectory=std::filesystem::path(tempRoot)/(L"meow-history-tests-"+std::to_wstring(GetCurrentProcessId()));
    std::filesystem::create_directories(historyDirectory);
    meow::ReplacementHistory history;history.open(historyDirectory.wstring());
    auto recordId=history.add(L"test.exe",L"basic",L"私人测试原文",L"私人测试原文喵");
    check(history.list().find(L"私人测试原文")==std::wstring::npos,"history metadata excludes text");
    meow::ReplacementHistory reloaded;reloaded.open(historyDirectory.wstring());
    check(reloaded.reveal(recordId).find(L"私人测试原文")!=std::wstring::npos,"DPAPI history roundtrip");
    reloaded.remove(recordId);check(reloaded.reveal(recordId)==L"null","history deletion");
    std::filesystem::remove(historyDirectory/L"replacement-history.dat");
    std::filesystem::remove(historyDirectory);
    auto cipher=meow::privateEncrypt(L"你好，喵🐱",L"test-password");
    check(cipher.ok,"private encryption");
    auto plain=meow::privateDecrypt(cipher.text,L"test-password");
    check(plain.ok&&plain.text==L"你好，喵🐱","private cipher Unicode roundtrip");
    check(!meow::privateDecrypt(cipher.text,L"wrong-password").ok,"private cipher rejects wrong password");
    auto cipher2=meow::privateEncrypt(L"你好，喵🐱",L"test-password");
    check(cipher2.ok&&cipher2.text!=cipher.text,"private cipher randomized");
    auto damaged=cipher.text;damaged.back()=damaged.back()==L'喵'?L'咪':L'喵';
    check(!meow::privateDecrypt(damaged,L"test-password").ok,"private cipher authentication");
    const auto publicText=meow::publicEncode(L"你好，世界！🐱\nHello.");
    check(publicText.ok&&publicText.text.find(L"M4U1")==std::wstring::npos,"public v2 hides ASCII header");
    check(publicText.text.find(L'，')!=std::wstring::npos&&publicText.text.find(L'。')!=std::wstring::npos,"public v2 adds sentence punctuation");
    const auto decoded=meow::publicDecode(publicText.text);
    check(decoded.ok&&decoded.text==L"你好，世界！🐱\nHello.","public Unicode and punctuation roundtrip");
    auto broken=publicText.text;const auto brokenAt=broken.find_first_of(L"喵咪呜嗷");
    check(brokenAt!=std::wstring::npos,"public v2 contains meow symbols");
    if(brokenAt!=std::wstring::npos)broken[brokenAt]=broken[brokenAt]==L'喵'?L'咪':L'喵';
    check(!meow::publicDecode(broken).ok,"public integrity check");
    const auto emptyPublic=meow::publicEncode(L"");
    check(emptyPublic.ok&&meow::publicDecode(emptyPublic.text).ok&&meow::publicDecode(emptyPublic.text).text.empty(),"public empty roundtrip");
    Style style;
    auto basic = engine.convert(L"今天成功了！明天继续。", style);
    check(basic.text == L"今天成功了喵！明天继续喵。", "basic conversion");
    check(basic.convertedSentences == 2, "sentence count");

    auto duplicate = engine.convert(basic.text, style);
    check(duplicate.text == basic.text, "duplicate prevention");

    auto reversed = engine.reverse(basic.text, style);
    check(reversed.text == L"今天成功了！明天继续。", "reverse conversion");

    auto protectedText = engine.convert(L"printf(\"Hello World\");\n你好。", style);
    check(protectedText.text == L"printf(\"Hello World\");\n你好喵。", "code protection");
    check(protectedText.protectedLines == 1, "protected count");

    const wchar_t* protectedSamples[] = {
        L"https://example.com/path?q=1", L"dev@example.com", L"C:\\work\\main.cpp",
        L"{\"name\":\"meow\"}", L"SELECT * FROM users;", L"#!/bin/sh",
        L"def hello():", L"E = m*c^2"
    };
    for (const auto* sample : protectedSamples) {
        auto safe = engine.convert(std::wstring(sample) + L"。", style);
        check(safe.text == std::wstring(sample) + L"。", "safety sample preserved");
        check(safe.protectedLines == 1, "safety sample counted");
    }

    style.probability = 0;
    check(engine.convert(L"不会变化。", style).text == L"不会变化。", "zero probability");
    style.probability = 100;

    style.suffix = L"🐱";
    style.repeat = 2;
    auto emoji = engine.convert(L"完成。", style);
    check(emoji.text == L"完成🐱🐱。", "emoji suffix");

    style.suffix = L"12345678901";
    check(Engine::codePointCount(Engine::normalizeSuffix(style.suffix)) == 10, "suffix length");

    style.suffix = L"喵";
    style.repeat = 1;
    style.beforePunctuation = true;
    auto after = engine.convert(L"完成！", style);
    check(after.text == L"完成喵！", "before punctuation");
    style.cadence = meow::Cadence::More;
    auto clauses=engine.convert(L"你好，世界。",style);
    check(clauses.text==L"你好喵，世界喵。","more mode converts each clause");
    check(engine.convert(L"先检查；再运行。",style).text==L"先检查喵；再运行喵。","more mode handles Chinese semicolon as natural text");
    check(engine.convert(L"先检查;再运行。",style).text==L"先检查喵;再运行喵。","more mode handles ASCII semicolon as natural text");
    check(engine.convert(L"你好：天气好，出门吧。",style).text==L"你好喵：天气好喵，出门吧喵。","more mode handles each colon and comma before punctuation");
    check(engine.convert(L"版本是1.2，继续。",style).text==L"版本是1.2喵，继续喵。","more mode preserves decimal points");
    check(engine.convert(L"价格1.",style).text==L"价格1.","more mode leaves unfinished decimal unchanged");
    check(engine.convert(clauses.text,style).text==clauses.text,"more mode avoids duplicates");
    check(engine.reverse(clauses.text,style).text==L"你好，世界。","more mode reverses before punctuation");
    style.cadence=meow::Cadence::Normal;
    check(engine.convert(L"你好，世界。",style).text==L"你好，世界喵。","normal mode skips short clause punctuation");
    style.cadence=meow::Cadence::Random;
    meow::Engine randomEngine(12345);
    auto randomText=randomEngine.convert(L"一，二，三，四，五，六，七，八，九，十。",style);
    check(randomText.convertedSentences>0&&randomText.convertedSentences<10,"random mode selects some punctuation");
    style.cadence=meow::Cadence::Normal;

    meow::AppState profile;
    profile.factionChosen=true;
    check(profile.hair == 100000, "normal virtual hair baseline");
    profile.sacrificeHair(1);
    check(profile.hair==100000,"other factions cannot sacrifice hair");
    check(profile.inputMode == meow::InputMode::Hybrid, "hybrid mode default");
    profile.style.suffix = L"汪";
    meow::Result event{L"", 1, 1, 1};
    profile.record(event, L"printf(\"Hello World\"); secret-content");
    check(profile.unlocked(L"hello_meow"), "first conversion achievement");
    check(profile.unlocked(L"beyond_meow"), "custom suffix achievement");
    check(profile.unlocked(L"last_sanity"), "safety achievement");
    check(profile.unlocked(L"hello_world"), "hello world achievement");
    profile.selectFaction(meow::Faction::VonNeumann);
    profile.sacrificeHair(1);
    check(profile.hair==99999&&profile.hairSacrifices==1,"single hair sacrifice");
    profile.hair=0;
    profile.sacrificeHair(1);
    check(profile.hair==-1&&profile.hairSacrifices==2,"hair can go negative after zero");
    profile.hair=-9999;
    profile.sacrificeHair(1);
    check(profile.hair==-9999,"hair overdraft has a floor");
    profile.hair=-5;
    profile.record(event);
    check(profile.hair==-5,"normal conversion does not erase hair overdraft");
    check(profile.unlocked(L"plaid_heir") && profile.unlocked(L"two_sides"), "faction achievements");
    const auto priorMeows=profile.turingMeows;
    profile.record(event);
    check(profile.turingMeows==priorMeows,"von conversions do not increase turing meows");
    profile.selectFaction(meow::Faction::Neutral);
    profile.record(event);
    check(profile.neutralConversions==1 && profile.exploration==16,"neutral exploration awards");
    profile.record(event);
    check(profile.exploration==17,"neutral style and route rewards only once");
    profile.selectFaction(meow::Faction::Turing);
    check(profile.switchesRemaining()==0,"beta faction switches limited to three per day");
    profile.selectFaction(meow::Faction::Neutral);
    check(profile.faction==meow::Faction::Turing,"fourth faction switch is blocked");
    meow::AppState split;
    split.factionChosen = false;
    split.selectFaction(meow::Faction::VonNeumann);
    split.sacrificeHair(1);
    check(split.unlocked(L"hair_sacrificer"), "von achievement unlocks in von");
    split.selectFaction(meow::Faction::Turing);
    check(!split.unlocked(L"hair_sacrificer"), "von achievement does not leak into turing");
    check(split.factionAchievements[L"von"].contains(L"hair_sacrificer"), "von achievement retained on switch");
    check(split.factionAchievementTimes[L"von"][L"hair_sacrificer"] > 0, "achievement unlock time recorded");
    const auto splitSnapshot = split.stateJson(L"waiting", L"ready");
    check(splitSnapshot.find(L"\"factionAchievements\"") != std::wstring::npos, "per-faction achievements in state snapshot");

    meow::AppState hard;
    hard.factionChosen = false;
    hard.selectFaction(meow::Faction::Turing);
    hard.conversions = 99;
    hard.generatedSuffixes = 4999;
    hard.protectedLines = 99;
    hard.record(event, L"");
    check(hard.unlocked(L"hundred_sentences"), "hundred conversions achievement");
    check(hard.unlocked(L"meow_5000"), "five thousand suffixes achievement");
    check(hard.unlocked(L"code_guardian"), "hundred protected lines achievement");
    check(!hard.unlocked(L"thousand_sentences"), "thousand conversions remains locked");
    for (int i = 0; i < 200; ++i) hard.recordHotkey();
    check(hard.unlocked(L"hotkey_200"), "two hundred hotkeys achievement");

    meow::AppState hairlock;
    hairlock.factionChosen = false;
    hairlock.selectFaction(meow::Faction::VonNeumann);
    hairlock.hair = 5;
    meow::AppState limited;
    limited.faction = meow::Faction::VonNeumann;
    limited.hair = 100000;
    limited.hairSacrifices = 0;
    limited.hairSacrificeWindowStart = 0;
    limited.hairSacrificeWindowCount = 0;
    for (int i = 0; i < 10; ++i) check(limited.sacrificeHair(1), "sacrifice allowed within window");
    check(!limited.sacrificeHair(1), "sacrifice limit enforced");
    check(limited.hair == 99990 && limited.hairSacrifices == 10, "limited sacrifice does not change hair");

    for (int i = 0; i < 100; ++i) {
        if (i % 10 == 0) {
            hairlock.hairSacrificeWindowStart = 0;
            hairlock.hairSacrificeWindowCount = 0;
        }
        hairlock.sacrificeHair(1);
    }
    check(hairlock.unlocked(L"hair_sacrifice_100"), "hundred hair sacrifices achievement");
    check(hairlock.unlocked(L"hair_debt"), "negative hair achievement");

    const auto snapshot = profile.stateJson(L"waiting", L"ready");
    check(snapshot.find(L"secret-content") == std::wstring::npos, "state snapshot excludes raw text");
    check(snapshot.find(L"\"inputMode\":\"hybrid\"") != std::wstring::npos, "input mode in state snapshot");
    check(snapshot.find(L"\"nickname\":\"喵友\"") != std::wstring::npos, "nickname in state snapshot");
    const auto transferDir=std::filesystem::path(tempRoot)/(L"meow-transfer-tests-"+std::to_wstring(GetCurrentProcessId()));
    std::filesystem::create_directories(transferDir);
    const char* names[]={"settings.json","styles.json","profile.json","input-apps.json",
        "achievements-turing.json","achievements-von.json","achievements-neutral.json"};
    for(const auto* name:names){std::ofstream file(transferDir/name,std::ios::binary);file<<"{\"test\":1}";}
    const auto archive=transferDir/L"backup.meowprofile";
    check(meow::exportProfile(transferDir.wstring(),L"测试喵",L"backup-password-123",archive.wstring()).ok,"encrypted profile export");
    {std::ofstream file(transferDir/names[0],std::ios::binary|std::ios::trunc);file<<"{\"test\":2}";}
    check(!meow::importProfile(transferDir.wstring(),L"别人的昵称",L"backup-password-123",archive.wstring()).ok,"profile nickname binding");
    check(!meow::importProfile(transferDir.wstring(),L"测试喵",L"wrong-password",archive.wstring()).ok,"wrong profile password rejected");
    check(meow::importProfile(transferDir.wstring(),L"测试喵",L"backup-password-123",archive.wstring()).ok,"encrypted profile import");
    {std::ifstream file(transferDir/names[0],std::ios::binary);std::string restored((std::istreambuf_iterator<char>(file)),{});check(restored=="{\"test\":1}","profile content restored");}
    std::filesystem::remove_all(transferDir);

    if (failed == 0) std::cout << "All core tests passed.\n";
    return failed == 0 ? 0 : 1;
}

