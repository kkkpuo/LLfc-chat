#pragma once
// ============================================================================
// day08 · AsioIOServicePool.h —— 让多个 io_context 跑在不同线程上的"事件循环池"
//
// 单 io_context 时所有连接的回调串行在一个线程，阻塞操作会拖住所有人。
// 池化后：主线程只跑 acceptor，新连接 round-robin 分给某个 io_context，
// 每个 io_context 各有一个工作线程，连接之间的读写/业务回调并行执行。
// ============================================================================
#include <boost/asio.hpp>
#include "Singleton.h"

#include <cstddef>
#include <memory>
#include <thread>
#include <vector>

class AsioIOServicePool : public Singleton<AsioIOServicePool>
{
    friend class Singleton<AsioIOServicePool>;   // 教程原文漏了 class，MSVC 会报错

public:
    using IOService = boost::asio::io_context;
    using Work = boost::asio::io_context::work;
    using WorkPtr = std::unique_ptr<Work>;

    ~AsioIOServicePool();
    AsioIOServicePool(const AsioIOServicePool&) = delete;
    AsioIOServicePool& operator=(const AsioIOServicePool&) = delete;

    // round-robin：轮流返回一个 io_context
    boost::asio::io_context& GetIOService();
    void Stop();

private:
    explicit AsioIOServicePool(std::size_t size = 2 /*std::thread::hardware_concurrency()*/);

    std::vector<IOService> _ioServices;
    std::vector<WorkPtr>   _works;
    std::vector<std::thread> _threads;
    std::size_t            _nextIOService;
};
