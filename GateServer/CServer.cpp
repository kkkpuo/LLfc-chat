// ============================================================================
// day04 · CServer.cpp
// ============================================================================
#include "CServer.h"
#include "HttpConnection.h"

CServer::CServer(net::io_context& ioc, unsigned short port)
    // 初始化列表的顺序要跟 .h 里的声明顺序一致，否则 MSVC/GCC 会给 reorder 警告。
    // acceptor(io_context, endpoint) 一步完成 socket() + bind() + listen()。
    : _acceptor(ioc, tcp::endpoint(tcp::v4(), port)),
      _ioc(ioc),
      _socket(ioc)
{
}

void CServer::Start()
{
    // 【本节的第一个核心点】异步操作的"续命"惯用法：
    // shared_from_this() 得到 self，被 lambda 捕获 -> 引用计数 +1
    // -> 从 now 到回调执行完，CServer 对象一定不会被析构。
    auto self = shared_from_this();

    // async_accept 立刻返回，真正的"接到连接"发生在 ioc.run() 的事件循环里。
    // 第二个参数是回调，签名固定为 (boost::system::error_code)。
    _acceptor.async_accept(_socket, [self](beast::error_code ec) {
        try {
            if (ec) {
                // 出错就放弃这个连接，但服务器不能停，继续挂下一个 accept。
                std::cout << "accept err is " << ec.message() << std::endl;
                self->Start();
                return;
            }

            std::cout << "accept a new connection" << std::endl;

            // 【本节的第二个核心点】move 语义移交所有权：
            // _socket 里是刚接到的 TCP 连接，move 给 HttpConnection 之后，
            // 这个 socket 就归那个连接对象管理；_socket 自己被"掏空"，
            // 可以继续作为下一次 async_accept 的容器。
            std::make_shared<HttpConnection>(std::move(self->_socket))->Start();

            // 继续监听下一个连接（链式异步，不是 while 循环）
            self->Start();
        }
        catch (const std::exception& exp) {
            std::cout << "exception is " << exp.what() << std::endl;
            self->Start();
        }
    });
}
