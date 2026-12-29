// ============================================================================
// day16 · ChatServer/main.cpp —— 聊天服务器入口
//
// 主线程的 io_context 只跑 acceptor（负责 accept）；
// 每条连接交给 AsioIOServicePool 里的某个 io_context，在独立线程里跑读写回调。
// ============================================================================
#include "AsioIOServicePool.h"
#include "CServer.h"
#include "ConfigMgr.h"
#include "const.h"

#include <csignal>

int main()
{
    try {
        auto& cfg = ConfigMgr::Inst();
        auto pool = AsioIOServicePool::GetInstance();

        net::io_context io_context;
        net::signal_set signals(io_context, SIGINT, SIGTERM);
        signals.async_wait([&io_context, pool](const boost::system::error_code& ec, int) {
            if (ec) {
                return;
            }
            std::cout << "\nreceive stop signal, shutting down..." << std::endl;
            io_context.stop();
            pool->Stop();
        });

        auto port_str = cfg["SelfServer"]["Port"];
        short port = static_cast<short>(std::atoi(port_str.c_str()));

        CServer s(io_context, port);
        io_context.run();
    }
    catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return 0;
}
