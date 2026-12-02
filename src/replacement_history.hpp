#pragma once
#include <string>
#include <vector>
#include <cstdint>
namespace meow {
struct ReplacementRecord {
 std::wstring id,app,route,before,after,status=L"applied";
 int64_t time=0;
};
class ReplacementHistory {
 std::wstring path_;
 std::vector<ReplacementRecord> records_;
 void prune();
public:
 void open(const std::wstring& directory);
 bool save();
 std::wstring add(const std::wstring& app,const std::wstring& route,const std::wstring& before,const std::wstring& after);
 std::wstring list() const;
 std::wstring reveal(const std::wstring& id) const;
 void remove(const std::wstring& id);
 void clear();
 void markUndone(const std::wstring& id);
};
}
