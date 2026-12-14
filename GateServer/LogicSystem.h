#pragma once
// ============================================================================
// day04 · LogicSystem.h —— 业务层：URL 路由表（单例）
//
// 设计模式：把"路由 -> 处理函数"存进 map，新增接口只要在构造函数里 RegGet 一行，
// 不用去改 HttpConnection::HandleReq 的 if/else。这就是"表驱动"思想。
// ============================================================================
#include "Singleton.h"
#include "const.h"

class HttpConnection;   // 前置声明，避免 LogicSystem.h <-> HttpConnection.h 循环包含

// 一个路由处理函数的类型：参数是"这条连接"的 shared_ptr，
// 回调里通过它往 _response 里写内容、读 _get_params。
using HttpHandler = std::function<void(std::shared_ptr<HttpConnection>)>;

class LogicSystem : public Singleton<LogicSystem>
{
    // GetInstance() 里 new LogicSystem 需要访问下面的私有构造函数
    friend class Singleton<LogicSystem>;

public:
    ~LogicSystem();
    bool HandleGet(std::string path, std::shared_ptr<HttpConnection> con);
    void RegGet(std::string url, HttpHandler handler);

    // day05 · POST 路由（/get_varifycode 等）
    bool HandlePost(std::string path, std::shared_ptr<HttpConnection> con);
    void RegPost(std::string url, HttpHandler handler);

private:
    LogicSystem();
    std::map<std::string, HttpHandler> _post_handlers;  // day05 POST 路由表
    std::map<std::string, HttpHandler> _get_handlers;   // day04 GET 路由表
};
