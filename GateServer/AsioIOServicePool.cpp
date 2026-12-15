// ============================================================================
// day08 · AsioIOServicePool.cpp
// ============================================================================
#include "AsioIOServicePool.h"

#include <iostream>

AsioIOServicePool::AsioIOServicePool(std::size_t size)
    : _ioServices(size),
      _works(size),
      _nextIOService(0)
{
    // 每个 io_context 配一个 work（"占位任务"），否则没连接时 run() 会立刻返回，
    // 工作线程直接退出，后面再来连接就没人处理了。
    for (std::size_t i = 0; i < size; ++i) {
        _works[i] = std::unique_ptr<Work>(new Work(_ioServices[i]));
    }

    // 每个 io_context 一个线程，线程里跑 run() 事件循环
    for (std::size_t i = 0; i < _ioServices.size(); ++i) {
        _threads.emplace_back([this, i]() {
            _ioServices[i].run();
        });
    }
}

AsioIOServicePool::~AsioIOServicePool()
{
    Stop();
    std::cout << "AsioIOServicePool destruct" << std::endl;
}

boost::asio::io_context& AsioIOServicePool::GetIOService()
{
    auto& service = _ioServices[_nextIOService++];
    if (_nextIOService == _ioServices.size()) {
        _nextIOService = 0;
    }
    return service;
}

void AsioIOServicePool::Stop()
{
    // 只 reset work 不会让已经进入 run() 的 io_context 退出——
    // 当 io_context 上还挂着读写/监听事件时，必须先 stop()，再释放 work。
    for (auto& work : _works) {
        if (work) {
            work->get_io_context().stop();
            work.reset();
        }
    }

    for (auto& t : _threads) {
        if (t.joinable()) {
            t.join();
        }
    }
}
