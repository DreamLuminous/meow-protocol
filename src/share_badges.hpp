#pragma once
#include <string>
#include <utility>

inline std::wstring shareBadgeName(const std::wstring& id){
    static constexpr std::pair<const wchar_t*,const wchar_t*> names[]={
        {L"hello_meow",L"Hello, Meow!"},{L"first_step",L"初入喵门"},{L"meow_1024",L"1024喵"},{L"meow_endless",L"喵海无涯"},
        {L"turing_forever",L"喵门永存"},{L"reject_meow",L"拒绝喵化"},{L"two_sides",L"两面派"},{L"absolute_neutral",L"绝对中立"},
        {L"style_creator",L"语言创造者"},{L"beyond_meow",L"不止于喵"},{L"own_school",L"自成一派"},{L"hello_world",L"Hello, World!"},
        {L"last_sanity",L"最后的理智"},{L"keyboard_master",L"键盘掌控者"},{L"turing_blessing",L"图灵的祝福"},{L"power_awaken",L"喵力觉醒"},
        {L"meow_civilization",L"喵星文明"},{L"plaid_heir",L"格子衫传人"},{L"hair_warning",L"发际线告急"},{L"no_hair",L"无发无天"},
        {L"not_found",L"404 Meow Not Found"},{L"raspberry",L"树莓派"},{L"binary_life",L"二进制人生"},{L"dual_master",L"双修大师"},
        {L"cat_cryptographer",L"猫咪密码学家"},{L"third_contact",L"第三类接触"},{L"turing_cat",L"图灵猫"},{L"timely_undo",L"及时止喵"},
        {L"free_observer",L"自由观察员"},{L"three_routes",L"三路通行"},{L"hair_sacrificer",L"献祭者"},{L"eternal_code",L"代码永恒"},
        {L"last_hair",L"最后一根"},{L"hundred_sentences",L"百句喵化"},{L"thousand_sentences",L"千句成章"},{L"meow_5000",L"五千喵"},
        {L"meow_50000",L"喵语长河"},{L"code_guardian",L"代码守门员"},{L"deep_observer",L"深海观察者"},{L"turing_500",L"图灵五百"},
        {L"von_5000",L"冯派五千"},{L"dual_500",L"双修宗师"},{L"faction_veteran",L"三派旅人"},{L"preset_collector",L"风格收藏家"},
        {L"apps_5",L"五路分流"},{L"hotkey_200",L"快捷键宗师"}
    };
    for(const auto& [key,value]:names)if(id==key)return value;
    return L"未知成就";
}
