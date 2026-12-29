#pragma once
// ============================================================================
// day16 · CServer.h —— 监听器：绑定端口 + 不断 accept 新连接
//
// 职责边界：
//   CServer  只负责 accept，新连接包装成 CSession 并登记到 _sessions 表
//   CSession 负责单条连接的读、写、关闭
//   LogicSystem 负责业务处理（独立线程消费消息队列）
// ============================================================================
#include "const.h"
#include "CSession.h"

class CServer
{
public:
    CServer(net::io_context& io_context, short port);
    ~CServer();

    // 连接断开后由 CSession 回调，把会话从表里移除
    void ClearSession(std::string uuid);

private:
    void HandleAccept(std::shared_ptr<CSession> new_session, const boost::system::error_code& error);
    void StartAccept();

private:
    net::io_context& _io_context;
    short _port;
    tcp::acceptor _acceptor;
    std::map<std::string, std::shared_ptr<CSession>> _sessions;  // uuid -> 会话
    std::mutex _mutex;                                           // 保护 _sessions
};
