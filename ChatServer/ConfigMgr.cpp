// ============================================================================
// day16 · ChatServer/ConfigMgr.cpp —— 用 Boost.PropertyTree 解析 config.ini
// ============================================================================
#include "ConfigMgr.h"

#include <boost/property_tree/ini_parser.hpp>
#include <boost/property_tree/ptree.hpp>

#include <filesystem>
#include <iostream>
#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

std::string Trim(const std::string& s)
{
    const auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const auto last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

// 依次找：当前工作目录 -> exe 所在目录 -> 向上 4 层（VS 的 bin\x64\Debug）
// 这样从 VS 启动、命令行在任意目录启动都能找到 config.ini。
std::filesystem::path FindConfigFile()
{
    namespace fs = std::filesystem;
    std::error_code ec;

    const fs::path cwd_file = fs::current_path(ec) / "config.ini";
    if (!ec && fs::exists(cwd_file)) {
        return cwd_file;
    }

#ifdef _WIN32
    char buf[MAX_PATH]{};
    const DWORD len = ::GetModuleFileNameA(nullptr, buf, MAX_PATH);
    if (len > 0) {
        fs::path dir = fs::path(buf).parent_path();
        for (int i = 0; i <= 4; ++i) {
            const fs::path candidate = dir / "config.ini";
            if (fs::exists(candidate)) {
                return candidate;
            }
            dir = dir.parent_path();
        }
    }
#endif
    return cwd_file;
}

}  // namespace

ConfigMgr::ConfigMgr()
{
    const auto config_path = FindConfigFile();
    std::cout << "Config path: " << config_path.string() << std::endl;

    boost::property_tree::ptree pt;
    boost::property_tree::read_ini(config_path.string(), pt);

    for (const auto& section_pair : pt) {
        const std::string& section_name = section_pair.first;
        const boost::property_tree::ptree& section_tree = section_pair.second;

        SectionInfo section_info;
        for (const auto& key_value_pair : section_tree) {
            section_info._section_datas[key_value_pair.first] =
                Trim(key_value_pair.second.get_value<std::string>());
        }
        _config_map[section_name] = section_info;
    }

    for (const auto& section_entry : _config_map) {
        std::cout << "[" << section_entry.first << "]" << std::endl;
        for (const auto& kv : section_entry.second._section_datas) {
            std::cout << kv.first << "=" << kv.second << std::endl;
        }
    }

    if (_config_map.find("SelfServer") == _config_map.end()) {
        throw std::runtime_error("config.ini: [SelfServer] section not found");
    }
}
