#pragma once
// ============================================================================
// day04 · CServer.h —— "监听器"：只负责绑定端口 + 不断接受新连接
//
// 职责边界（这一节最重要的设计思想）：
//   CServer          —— 一辈子只做一件事：accept，来一个连接就交出去
//   HttpConnection   —— 每个连接一个对象，负责读请求、写应答、超时
//   LogicSystem      —— 纯业务：URL -> 处理函数
// ============================================================================
#include "const.h"

// 必须继承 enable_shared_from_this：
// async_accept 是异步的，回调执行时 CServer 必须还活着，
// 所以回调里要抓住一个指向自己的 shared_ptr（self）。
class CServer : public std::enable_shared_from_this<CServer>
{
public:
    // 教程原文第二参数是 unsigned short& port（非常量引用）。
    // 端口只是个输入值，按值传递更安全（可以传字面量 8080，也不会被函数改写）。
    CServer(net::io_context& ioc, unsigned short port);
    void Start();

private:
    tcp::acceptor      _acceptor;  // 监听 socket，绑在 0.0.0.0:port
    net::io_context&   _ioc;       // 事件循环（引用，生命周期由 main 保证）
    tcp::socket        _socket;    // 每次 accept 用的"临时工位"，接到连接后被 move 走
};
