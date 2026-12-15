// ============================================================================
// day08 · CServer.cpp —— 监听 + 把每条新连接分给 AsioIOServicePool 的一个 io_context
// ============================================================================
#include "CServer.h"
#include "HttpConnection.h"
#include "AsioIOServicePool.h"

CServer::CServer(net::io_context& ioc, unsigned short port)
    // acceptor(io_context, endpoint) 一步完成 socket() + bind() + listen()。
    : _acceptor(ioc, tcp::endpoint(tcp::v4(), port))
{
}

void CServer::Start()
{
    // shared_from_this() 续命：回调执行时 CServer 必须还活着
    auto self = shared_from_this();

    // day08 · 不再用主 io_context 处理连接，而是从池子里轮询取一个
    auto& io_context = AsioIOServicePool::GetInstance()->GetIOService();
    std::shared_ptr<HttpConnection> new_con = std::make_shared<HttpConnection>(io_context);

    // 把 new_con 的 socket 交给 acceptor 填连接；回调里 new_con 被捕获，
    // 保证连接对象在 accept 完成前不会被析构。
    _acceptor.async_accept(new_con->GetSocket(), [self, new_con](beast::error_code ec) {
        try {
            if (ec) {
                // 出错就放弃这个连接，但服务器不能停，继续挂下一个 accept。
                std::cout << "accept err is " << ec.message() << std::endl;
                self->Start();
                return;
            }

            std::cout << "accept a new connection" << std::endl;

            // 新连接的读写/业务回调都跑在它所属 io_context 的工作线程里
            new_con->Start();

            // 继续监听下一个连接（链式异步，不是 while 循环）
            self->Start();
        }
        catch (const std::exception& exp) {
            std::cout << "exception is " << exp.what() << std::endl;
            self->Start();
        }
    });
}
