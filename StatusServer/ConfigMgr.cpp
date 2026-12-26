// ============================================================================
// day07 · ConfigMgr.cpp —— 用 Boost.PropertyTree 解析 config.ini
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

// 教程用 boost::filesystem::current_path() / "config.ini"，要求「工作目录 == 工程目录」
// 且需要链接编译好的 boost_filesystem 库。本机 boost 1.81 只有头文件、没编 stage/lib，
// 所以改用 C++17 std::filesystem（零额外依赖），并顺手做了几个常见位置的兜底：
//   1) 当前工作目录  2) exe 所在目录  3) exe 目录逐级向上 4 层（VS 的 bin\x64\Debug）
std::string Trim(const std::string& s)
{
    const auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const auto last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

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
    return cwd_file;   // 找不到就返回工作目录路径，让 read_ini 抛出可读的异常
}

}  // namespace

ConfigMgr::ConfigMgr()
{
    const auto config_path = FindConfigFile();
    std::cout << "Config path: " << config_path.string() << std::endl;

    boost::property_tree::ptree pt;
    boost::property_tree::read_ini(config_path.string(), pt);

    // 第一层遍历 section，第二层遍历 section 内的 key=value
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

    // 打印一遍，启动时能直观看到配置有没有读进来
    for (const auto& section_entry : _config_map) {
        std::cout << "[" << section_entry.first << "]" << std::endl;
        for (const auto& kv : section_entry.second._section_datas) {
            std::cout << kv.first << "=" << kv.second << std::endl;
        }
    }

    if (_config_map.find("StatusServer") == _config_map.end()) {
        throw std::runtime_error("config.ini: [StatusServer] section not found");
    }
}
