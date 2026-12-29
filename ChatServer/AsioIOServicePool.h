#pragma once
// ============================================================================
// day16 · AsioIOServicePool.h —— 多个 io_context 各跑一个线程的"事件循环池"
//
// 主线程的 io_context 只跑 acceptor 负责 accept；新连接交给池里某个
// io_context 负责后续读写回调，连接之间互不阻塞。
// ============================================================================
#include <boost/asio.hpp>
#include "Singleton.h"

#include <cstddef>
#include <memory>
#include <thread>
#include <vector>

class AsioIOServicePool : public Singleton<AsioIOServicePool>
{
    friend class Singleton<AsioIOServicePool>;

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
