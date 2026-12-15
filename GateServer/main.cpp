// ============================================================================
// day04 · main.cpp —— 程序入口：造 io_context，挂信号，启动监听，跑事件循环
// ============================================================================
#include "CServer.h"
#include "ConfigMgr.h"
#include "const.h"

#include <boost/core/ignore_unused.hpp>
#include <csignal>

int main()
{
    try
    {
        // day07 端口不再写死，从 [GateServer] Port 读；day08 配置改为单例 ConfigMgr::Inst()
        std::string gate_port_str = ConfigMgr::Inst()["GateServer"]["Port"];
        unsigned short gate_port = gate_port_str.empty()
            ? 8080
            : static_cast<unsigned short>(std::atoi(gate_port_str.c_str()));

        // {1} 表示"单线程事件循环"：所有回调都在调用 run() 的这个线程里串行执行，
        // 因此本节代码暂时不需要加锁。这也是 asio 初学者最推荐的配置。
        net::io_context ioc{ 1 };

        // Ctrl+C / 系统终止信号 -> 优雅退出，而不是被强杀
        boost::asio::signal_set signals(ioc, SIGINT, SIGTERM);
        signals.async_wait([&ioc](const boost::system::error_code& error, int signal_number)
            {
                boost::ignore_unused(signal_number);
                if (error) {
                    return;
                }
                std::cout << "\nreceive stop signal, shutting down..." << std::endl;
                ioc.stop();
            });

        // 注意用 make_shared：CServer 继承了 enable_shared_from_this，
        // 只有被 shared_ptr 管理的对象才能调用 shared_from_this()。
        std::make_shared<CServer>(ioc, gate_port)->Start();

        std::cout << "GateServer listening on http://localhost:" << gate_port << std::endl;
        std::cout << "try: /get_test?key1=value1 and POST /get_varifycode {\"email\":\"a@b.com\"}" << std::endl;

        // run() 会一直阻塞，直到没有待处理的异步任务（或 ioc.stop()）。
        ioc.run();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return 0;
}
