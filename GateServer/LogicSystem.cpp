// ============================================================================
// day04 · LogicSystem.cpp
// ============================================================================
#include "LogicSystem.h"
#include "HttpConnection.h"   // 回调里要用 connection->_response / _get_params 的完整定义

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
