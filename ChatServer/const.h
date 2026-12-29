#pragma once
// ============================================================================
// day16 · ChatServer/const.h
// 聊天服务公共头：第三方库、协议常量、消息 ID、错误码、配置单例。
// 与客户端 tcpMgr 的帧格式保持一致：2 字节消息 ID + 2 字节消息体长度（大端）+ 消息体。
// ============================================================================
#include <boost/asio.hpp>
#include <boost/uuid/uuid.hpp>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/uuid/uuid_io.hpp>

#include <json/json.h>
#include <json/reader.h>
#include <json/value.h>

#include <atomic>
#include <condition_variable>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <utility>

namespace net = boost::asio;
using tcp = boost::asio::ip::tcp;

// 单包消息体上限：既防恶意超大长度撑爆内存，也决定 MsgNode 的缓冲上限
#define MAX_LENGTH (1024 * 2)

// 帧头：2 字节消息 ID + 2 字节消息体长度
#define HEAD_TOTAL_LEN 4
#define HEAD_ID_LEN 2
#define HEAD_DATA_LEN 2

// 消息 ID（数值与客户端 global.h 的 ReqId 手动保持一致）
enum MSG_ID {
    MSG_CHAT_LOGIN = 1005,   // 客户端连上 ChatServer 后发的第一包：{uid, token}
};

// 业务错误码（day17 登录校验开始使用，数值与 GateServer/const.h 一致）
enum ErrorCodes {
    Success = 0,
    Error_Json = 1001,
    RPCFailed = 1002,
    VarifyExpired = 1003,
    VarifyCodeErr = 1004,
    UserExist = 1005,
    PasswdErr = 1006,
    EmailNotMatch = 1007,
    PasswdUpFailed = 1008,
    PasswdInvalid = 1009,
    UidInvalid = 1010,
    TokenInvalid = 1011,
};

// day08 · 配置改为单例：包含 const.h 后直接用 ConfigMgr::Inst()["SelfServer"]["Port"]。
#include "ConfigMgr.h"
