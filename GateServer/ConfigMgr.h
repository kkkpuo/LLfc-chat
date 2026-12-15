#pragma once
// ============================================================================
// day07 · ConfigMgr.h —— 配置管理（读取 config.ini）
//
// 一个 ini 文件 = 若干 [section]，每个 section = 若干 key=value。
// 用 std::map<std::string, SectionInfo> 表示，SectionInfo 内部再放一张
// std::map<std::string, std::string>，所以可以写成 gCfgMgr["GateServer"]["Port"]。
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
        return *this;   // 教程原文漏了 return，赋值后行为未定义，这里补上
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
    // day08 · 改成单例：配置全局只有一份，谁要用就 ConfigMgr::Inst()。
    // 函数内的 static 局部变量在 C++11 起保证线程安全初始化（首次调用时构造）。
    static ConfigMgr& Inst() {
        static ConfigMgr cfg_mgr;
        return cfg_mgr;
    }

    ~ConfigMgr() { _config_map.clear(); }

    // 按值返回 SectionInfo（教程写法）：找不到 section 就返回空的，
    // 避免 _config_map[section] 在 map 里插入脏数据。
    SectionInfo operator[](const std::string& section) const {
        auto it = _config_map.find(section);
        if (it == _config_map.end()) {
            return SectionInfo();
        }
        return it->second;
    }

    // 全局唯一实例，禁掉拷贝/赋值即可，不需要教程里的空壳拷贝构造
    ConfigMgr(const ConfigMgr&) = delete;
    ConfigMgr& operator=(const ConfigMgr&) = delete;

private:
    ConfigMgr();   // 只能通过 Inst() 获取

    std::map<std::string, SectionInfo> _config_map;
};
