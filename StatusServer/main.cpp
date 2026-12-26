#include "StatusServiceImpl.h"
#include "const.h"

#include <boost/asio.hpp>
#include <csignal>
#include <exception>
#include <iostream>
#include <memory>
#include <thread>

void RunServer()
{
    auto& cfg = ConfigMgr::Inst();
    const std::string server_address = cfg["StatusServer"]["Host"] + ":" + cfg["StatusServer"]["Port"];

    StatusServiceImpl service;

    grpc::ServerBuilder builder;
    builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
    builder.RegisterService(&service);

    std::unique_ptr<grpc::Server> server(builder.BuildAndStart());
    if (!server) {
        throw std::runtime_error("StatusServer failed to start on " + server_address);
    }
    std::cout << "StatusServer listening on " << server_address << std::endl;

    // gRPC 的 server->Wait() 本身是阻塞的，这里用 Boost.Asio 的 signal_set 捕获
    // Ctrl+C / SIGTERM，再调 server->Shutdown() 走优雅退出流程。
    boost::asio::io_context io_context;
    boost::asio::signal_set signals(io_context, SIGINT, SIGTERM);
    signals.async_wait([&server](const boost::system::error_code& error, int signal_number) {
        (void)signal_number;
        if (!error) {
            std::cout << "Shutting down StatusServer..." << std::endl;
            server->Shutdown();
        }
    });

    // signal_set 需要一个线程 run() 才会真正监听信号
    std::thread([&io_context]() { io_context.run(); }).detach();

    server->Wait();
    io_context.stop();
}

int main(int argc, char** argv)
{
    (void)argc;
    (void)argv;
    try {
        RunServer();
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    return 0;
}
