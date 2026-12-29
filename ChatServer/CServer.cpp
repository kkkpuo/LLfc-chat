// ============================================================================
// day16 · CServer.cpp
// ============================================================================
#include "CServer.h"
#include "AsioIOServicePool.h"

#include <iostream>

CServer::CServer(net::io_context& io_context, short port)
    : _io_context(io_context),
      _port(port),
      _acceptor(io_context, tcp::endpoint(tcp::v4(), static_cast<unsigned short>(port)))
{
    std::cout << "Server start success, listen on port : " << _port << std::endl;
    StartAccept();
}

CServer::~CServer()
{
    std::cout << "CServer destruct" << std::endl;
}

void CServer::StartAccept()
{
    // 从池里轮询拿一个 io_context 给新连接用，这样每条连接的读写回调分散到不同线程
    auto& io_context = AsioIOServicePool::GetInstance()->GetIOService();
    std::shared_ptr<CSession> new_session = std::make_shared<CSession>(io_context, this);

    _acceptor.async_accept(
        new_session->GetSocket(),
        std::bind(&CServer::HandleAccept, this, new_session, std::placeholders::_1));
}

void CServer::HandleAccept(std::shared_ptr<CSession> new_session,
                           const boost::system::error_code& error)
{
    if (!error) {
        // 先登记到会话表再 Start：避免 Start 后立刻读失败回调 ClearSession 时表里还没有它
        {
            std::lock_guard<std::mutex> lock(_mutex);
            _sessions.insert(std::make_pair(new_session->GetUuid(), new_session));
        }
        new_session->Start();
        std::cout << "new session accepted, uuid is " << new_session->GetUuid() << std::endl;
    }
    else {
        std::cout << "session accept failed, error is " << error.what() << std::endl;
    }

    // 无论这次成功与否，继续监听下一个连接
    StartAccept();
}

void CServer::ClearSession(std::string uuid)
{
    std::lock_guard<std::mutex> lock(_mutex);
    auto it = _sessions.find(uuid);
    if (it != _sessions.end()) {
        std::cout << "ClearSession, uuid is " << uuid << std::endl;
        _sessions.erase(it);
    }
}
