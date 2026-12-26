#pragma once
// ============================================================================
// day14 · StatusServer/const.h
// 状态服务只需要错误码和 ConfigMgr；保持与 GateServer/const.h 的数值一致。
// ============================================================================
#include <cstdlib>
#include <iostream>
#include <string>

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
};

#include "ConfigMgr.h"
