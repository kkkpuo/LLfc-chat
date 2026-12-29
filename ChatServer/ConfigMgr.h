#pragma once
// ============================================================================
// day16 · ChatServer/ConfigMgr.h —— 读取 config.ini（与 GateServer 同一套实现）
//
// 一个 ini 文件 = 若干 [section]，每个 section = 若干 key=value。
// 用 map 表示后可以写成 ConfigMgr::Inst()["SelfServer"]["Port"]。
// ============================================================================
#include <map>
#include <string>

struct SectionInfo {
    SectionInfo() {}
    ~SectionInfo() { _section_datas.clear(); }

    SectionInfo(const SectionInfo& src) : _section_datas(src._section_datas) {}

    SectionInfo& operator=(const SectionInfo& src) {
        if (&src != this) {
            _section_datas = src._section_datas;
        }
        return *this;
    }

    // 找不到 key 时返回空串，调用方不必处理异常
    std::string operator[](const std::string& key) const {
        auto it = _section_datas.find(key);
        if (it == _section_datas.end()) {
            return "";
        }
        return it->second;
    }

    std::map<std::string, std::string> _section_datas;
};

class ConfigMgr
{
public:
    // 函数内 static 局部变量在 C++11 起保证线程安全初始化
    static ConfigMgr& Inst() {
        static ConfigMgr cfg_mgr;
        return cfg_mgr;
    }

    ~ConfigMgr() { _config_map.clear(); }

    SectionInfo operator[](const std::string& section) const {
        auto it = _config_map.find(section);
        if (it == _config_map.end()) {
            return SectionInfo();
        }
        return it->second;
    }

    ConfigMgr(const ConfigMgr&) = delete;
    ConfigMgr& operator=(const ConfigMgr&) = delete;

private:
    ConfigMgr();

    std::map<std::string, SectionInfo> _config_map;
};
