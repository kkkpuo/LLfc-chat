// ============================================================================
// day04 · LogicSystem.cpp
// ============================================================================
#include "LogicSystem.h"
#include "HttpConnection.h"   // 回调里要用 connection->_response / _get_params 的完整定义
#include "VerifyGrpcClient.h" // day07：/get_varifycode 改走 gRPC
#include "RedisMgr.h"         // day11：注册时校验 redis 里的验证码
#include "MysqlMgr.h"         // day11：注册用户写入 Mysql
#include "StatusGrpcClient.h"  // day14：登录后向 StatusServer 要聊天服务器地址与 token

LogicSystem::LogicSystem()
{
    // 本节唯一的路由：GET /get_test
    // 浏览器敲 http://localhost:8080/get_test 就会走到这个 lambda。
    RegGet("/get_test", [](std::shared_ptr<HttpConnection> connection) {
        beast::ostream(connection->Response().body()) << "receive get_test req" << std::endl;

        int i = 0;
        for (const auto& elem : connection->GetParams()) {
            ++i;
            beast::ostream(connection->Response().body())
                << "param" << i << " key is " << elem.first
                << ", value is " << elem.second << std::endl;
        }
        // 【小提醒】_get_params 是 unordered_map，回显的参数顺序不保证和 URL 里一致，
        // 这是哈希表的正常行为，不是 bug；想按 key 排序就把类型换成 std::map。
    });

    // day07 · POST /get_varifycode
    // 客户端「获取验证码」发 {"email":"xxx@xx.com"}；day05 只是把 email 原样回显，
    // 本节改成通过 gRPC 调 VarifyServer 真正去发邮件，再把 RPC 的 error 回给客户端。
    // 教程原文用 connection->_request / _response（友元直接摸私有成员），
    // 本工程沿用 day04 的公开访问器，避开 MSVC「友元 + lambda」的 C2248 差异。
    RegPost("/get_varifycode", [](std::shared_ptr<HttpConnection> connection) {
        auto body_str = beast::buffers_to_string(connection->Request().body().data());
        std::cout << "receive body is " << body_str << std::endl;
        connection->Response().set(http::field::content_type, "text/json");

        Json::Value  root;
        Json::Value  src_root;
        Json::Reader reader;
        if (!reader.parse(body_str, src_root)) {
            std::cout << "Failed to parse JSON data!" << std::endl;
            root["error"] = ErrorCodes::Error_Json;
            beast::ostream(connection->Response().body()) << root.toStyledString();
            return;  // 教程写 return true；本工程 HttpHandler 是 void，返回值会被丢弃
        }

        auto email = src_root["email"].asString();
        std::cout << "email is " << email << std::endl;

        // day07：同步 RPC。VarifyServer 还没实现（下一节），调用会失败并返回
        // error = RPCFailed(1002)；服务端起来后这里就会拿到真实的 error / code。
        message::GetVarifyRsp rsp = VerifyGrpcClient::GetInstance()->GetVarifyCode(email);
        root["error"] = rsp.error();
        root["email"] = src_root["email"];
        beast::ostream(connection->Response().body()) << root.toStyledString();
    });

    // day11 · POST /user_register
    // 客户端「确定」发 {user, email, passwd, confirm, varifycode}。
    // 校验链路：JSON 合法 → 两次密码一致 → redis 里验证码存在且相等 → 写 Mysql。
    // 每一步失败都直接回 {error: 对应错误码}，成功回 {error:0, uid, email, user...}。
    RegPost("/user_register", [](std::shared_ptr<HttpConnection> connection) {
        auto body_str = beast::buffers_to_string(connection->Request().body().data());
        std::cout << "receive body is " << body_str << std::endl;
        connection->Response().set(http::field::content_type, "text/json");

        Json::Value  root;
        Json::Value  src_root;
        Json::Reader reader;
        if (!reader.parse(body_str, src_root)) {
            std::cout << "Failed to parse JSON data!" << std::endl;
            root["error"] = ErrorCodes::Error_Json;
            beast::ostream(connection->Response().body()) << root.toStyledString();
            return;
        }

        auto email   = src_root["email"].asString();
        auto name    = src_root["user"].asString();
        // day14：客户端密码经 xorString 异或，服务端解码回明文再比对/入库
        auto pwd     = XorDecodePwd(src_root["passwd"].asString());
        auto confirm = XorDecodePwd(src_root["confirm"].asString());

        // ① 两次密码一致（客户端已拦一次，服务端必须再校验，不能信客户端）
        if (pwd != confirm) {
            std::cout << "password err" << std::endl;
            root["error"] = ErrorCodes::PasswdErr;
            beast::ostream(connection->Response().body()) << root.toStyledString();
            return;
        }

        // ② 先查 redis 中 email 对应的验证码：key 与 VarifyServer 写入时一致（code_ + email）
        std::string varify_code;
        bool b_get_varify = RedisMgr::GetInstance()->Get(CODEPREFIX + email, varify_code);
        if (!b_get_varify) {
            std::cout << "get varify code expired" << std::endl;
            root["error"] = ErrorCodes::VarifyExpired;
            beast::ostream(connection->Response().body()) << root.toStyledString();
            return;
        }

        // ③ 验证码比对
        if (varify_code != src_root["varifycode"].asString()) {
            std::cout << "varify code error" << std::endl;
            root["error"] = ErrorCodes::VarifyCodeErr;
            beast::ostream(connection->Response().body()) << root.toStyledString();
            return;
        }

        // ④ 写入数据库（存储过程内部再查重，返回新 uid / 0 已存在 / -1 数据库异常）
        int uid = MysqlMgr::GetInstance()->RegUser(name, email, pwd);
        if (uid == 0 || uid == -1) {
            std::cout << "user or email exist (or db error), uid=" << uid << std::endl;
            root["error"] = ErrorCodes::UserExist;
            beast::ostream(connection->Response().body()) << root.toStyledString();
            return;
        }
        root["error"] = ErrorCodes::Success;
        root["uid"] = uid;
        root["email"] = email;
        root["user"] = name;
        root["passwd"] = pwd;
        root["confirm"] = confirm;
        root["varifycode"] = src_root["varifycode"].asString();
        beast::ostream(connection->Response().body()) << root.toStyledString();
    });

    // day13 · POST /reset_pwd
    // 客户端重置界面「确定」发 {user, email, passwd, varifycode}。
    // 校验链路：JSON 合法 → redis 里验证码存在且相等 → user 表里 name/email 匹配 → 更新密码。
    RegPost("/reset_pwd", [](std::shared_ptr<HttpConnection> connection) {
        auto body_str = beast::buffers_to_string(connection->Request().body().data());
        std::cout << "receive body is " << body_str << std::endl;
        connection->Response().set(http::field::content_type, "text/json");

        Json::Value  root;
        Json::Value  src_root;
        Json::Reader reader;
        if (!reader.parse(body_str, src_root)) {
            std::cout << "Failed to parse JSON data!" << std::endl;
            root["error"] = ErrorCodes::Error_Json;
            beast::ostream(connection->Response().body()) << root.toStyledString();
            return;
        }

        auto email = src_root["email"].asString();
        auto name  = src_root["user"].asString();
        auto pwd   = XorDecodePwd(src_root["passwd"].asString());

        // ① 查 redis 中 email 对应的验证码
        std::string varify_code;
        bool b_get_varify = RedisMgr::GetInstance()->Get(CODEPREFIX + email, varify_code);
        if (!b_get_varify) {
            std::cout << "get varify code expired" << std::endl;
            root["error"] = ErrorCodes::VarifyExpired;
            beast::ostream(connection->Response().body()) << root.toStyledString();
            return;
        }

        // ② 验证码比对
        if (varify_code != src_root["varifycode"].asString()) {
            std::cout << "varify code error" << std::endl;
            root["error"] = ErrorCodes::VarifyCodeErr;
            beast::ostream(connection->Response().body()) << root.toStyledString();
            return;
        }

        // ③ 用户名和邮箱是否匹配
        if (!MysqlMgr::GetInstance()->CheckEmail(name, email)) {
            std::cout << "user email not match" << std::endl;
            root["error"] = ErrorCodes::EmailNotMatch;
            beast::ostream(connection->Response().body()) << root.toStyledString();
            return;
        }

        // ④ 更新密码
        if (!MysqlMgr::GetInstance()->UpdatePwd(name, pwd)) {
            std::cout << "update pwd failed" << std::endl;
            root["error"] = ErrorCodes::PasswdUpFailed;
            beast::ostream(connection->Response().body()) << root.toStyledString();
            return;
        }

        std::cout << "succeed to update password" << std::endl;
        root["error"] = ErrorCodes::Success;
        root["email"] = email;
        root["user"] = name;
        root["passwd"] = pwd;
        root["varifycode"] = src_root["varifycode"].asString();
        beast::ostream(connection->Response().body()) << root.toStyledString();
    });

    // day14 · POST /user_login
    // 客户端登录发 {user, passwd}；校验链路：JSON 合法 → 查库比对密码 →
    // gRPC 调 StatusServer 拿一台 ChatServer 的 host/port/token → 回给客户端。
    RegPost("/user_login", [](std::shared_ptr<HttpConnection> connection) {
        auto body_str = beast::buffers_to_string(connection->Request().body().data());
        std::cout << "receive body is " << body_str << std::endl;
        connection->Response().set(http::field::content_type, "text/json");

        Json::Value  root;
        Json::Value  src_root;
        Json::Reader reader;
        if (!reader.parse(body_str, src_root)) {
            std::cout << "Failed to parse JSON data!" << std::endl;
            root["error"] = ErrorCodes::Error_Json;
            beast::ostream(connection->Response().body()) << root.toStyledString();
            return;
        }

        auto name = src_root["user"].asString();
        auto pwd  = XorDecodePwd(src_root["passwd"].asString());

        UserInfo userInfo;
        if (!MysqlMgr::GetInstance()->CheckPwd(name, pwd, userInfo)) {
            std::cout << "user pwd not match" << std::endl;
            root["error"] = ErrorCodes::PasswdInvalid;
            beast::ostream(connection->Response().body()) << root.toStyledString();
            return;
        }

        auto reply = StatusGrpcClient::GetInstance()->GetChatServer(userInfo.uid);
        if (reply.error()) {
            std::cout << "grpc get chat server failed, error is " << reply.error() << std::endl;
            root["error"] = ErrorCodes::RPCFailed;
            beast::ostream(connection->Response().body()) << root.toStyledString();
            return;
        }

        std::cout << "succeed to load userinfo uid is " << userInfo.uid << std::endl;
        root["error"] = ErrorCodes::Success;
        root["user"] = name;
        root["uid"] = userInfo.uid;
        root["token"] = reply.token();
        root["host"] = reply.host();
        root["port"] = reply.port();
        beast::ostream(connection->Response().body()) << root.toStyledString();
    });
}

LogicSystem::~LogicSystem() = default;

void LogicSystem::RegGet(std::string url, HttpHandler handler)
{
    _get_handlers.insert(std::make_pair(std::move(url), std::move(handler)));
}

bool LogicSystem::HandleGet(std::string path, std::shared_ptr<HttpConnection> con)
{
    // 教程原文是 _get_handlers[path](con)：operator[] 在 key 不存在时会插入一个
    // "空 std::function"，万一判断漏了就会抛 std::bad_function_call。
    // 先用 find 拿迭代器，既安全又少一次查找。
    auto it = _get_handlers.find(path);
    if (it == _get_handlers.end()) {
        return false;
    }

    it->second(con);
    return true;
}

void LogicSystem::RegPost(std::string url, HttpHandler handler)
{
    _post_handlers.insert(std::make_pair(std::move(url), std::move(handler)));
}

bool LogicSystem::HandlePost(std::string path, std::shared_ptr<HttpConnection> con)
{
    // 同 HandleGet：先 find 再调用，不用 operator[]（key 不存在会插入空 std::function）
    auto it = _post_handlers.find(path);
    if (it == _post_handlers.end()) {
        return false;
    }

    it->second(con);
    return true;
}
