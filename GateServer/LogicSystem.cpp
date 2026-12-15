// ============================================================================
// day04 · LogicSystem.cpp
// ============================================================================
#include "LogicSystem.h"
#include "HttpConnection.h"   // 回调里要用 connection->_response / _get_params 的完整定义
#include "VerifyGrpcClient.h" // day07：/get_varifycode 改走 gRPC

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
