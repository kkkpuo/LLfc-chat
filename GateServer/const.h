#pragma once
// ============================================================================
// day04 · const.h
// 把本节所有 cpp 都要用到的 boost 头文件和"命名空间简称"集中在一个文件里。
// 以后新建 .h / .cpp 只要 #include "const.h"，不用每次重复写一大堆 include。
// ============================================================================
#include <boost/beast/http.hpp>
#include <boost/beast.hpp>
#include <boost/asio.hpp>

// day05 新增：JsonCpp（解析 POST 请求的 JSON body）
#include <json/json.h>
#include <json/value.h>
#include <json/reader.h>

#include <cassert>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>

// 下面四个别名是 boost 官方 example 的写法，不是必须的，只是为了少打字：
//   boost::beast            -> beast
//   boost::beast::http      -> http
//   boost::asio             -> net   (network 的意思)
//   boost::asio::ip::tcp    -> tcp
namespace beast = boost::beast;      // from <boost/beast.hpp>
namespace http  = beast::http;       // from <boost/beast/http.hpp>
namespace net   = boost::asio;       // from <boost/asio.hpp>
using tcp       = boost::asio::ip::tcp;  // from <boost/asio/ip/tcp.hpp>

// day11 · 验证码在 redis 里的 key 前缀，必须和 VarifyServer/const.js 的 code_prefix 一致
#define CODEPREFIX "code_"

// day05 · 业务错误码（写在应答 JSON 的 "error" 字段里，客户端 regist 读取）
// 注意：和客户端 global.h 里的 ErrorCodes 是两套枚举，数值要手动保持一致。
enum ErrorCodes {
    Success = 0,
    Error_Json = 1001,      // Json 解析错误
    RPCFailed = 1002,       // RPC 请求错误（day07 起 gRPC 章节用）
    VarifyExpired = 1003,   // day11：redis 里取不到验证码（已过期）
    VarifyCodeErr = 1004,   // day11：验证码不匹配
    UserExist = 1005,       // day11：用户名或邮箱已存在
    PasswdErr = 1006,       // day11：密码与确认密码不一致
    EmailNotMatch = 1007,   // day13：用户名与邮箱不匹配
    PasswdUpFailed = 1008,  // day13：更新密码失败
    PasswdInvalid = 1009,   // day14：用户名或密码错误
};

// day14 · 登录时从数据库查出的用户信息
struct UserInfo {
    int uid = 0;
    std::string name;
    std::string email;
    std::string pwd;
};

// day14 · 与客户端 global.cpp 的 xorString 对称：按字符串长度取模 255 作为密钥逐字节异或。
// 客户端发出前加密，服务端收到后解码还原成明文再入库/比对，保证既有库里的明文账号仍可登录。
inline std::string XorDecodePwd(const std::string& input) {
    if (input.empty()) {
        return input;
    }
    std::string out = input;
    const unsigned char key = static_cast<unsigned char>(out.size() % 255);
    for (char& ch : out) {
        ch = static_cast<char>(static_cast<unsigned char>(ch) ^ key);
    }
    return out;
}

// day08 · 配置改为单例：包含 const.h 后直接用 ConfigMgr::Inst()["Section"]["Key"]。
// （day07 的全局 gCfgMgr 已删除；Inst() 内部静态局部变量保证只读一次 ini。）
#include "ConfigMgr.h"
