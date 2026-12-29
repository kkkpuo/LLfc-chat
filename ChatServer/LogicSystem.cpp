// ============================================================================
// day16 · LogicSystem.cpp
// ============================================================================
#include "LogicSystem.h"

#include <iostream>

LogicSystem::LogicSystem() : _b_stop(false)
{
    RegisterCallBacks();
    _worker_thread = std::thread(&LogicSystem::DealMsg, this);
}

LogicSystem::~LogicSystem()
{
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _b_stop = true;
    }
    _consume.notify_one();
    if (_worker_thread.joinable()) {
        _worker_thread.join();
    }
}

void LogicSystem::RegisterCallBacks()
{
    _fun_callbacks[MSG_CHAT_LOGIN] = std::bind(&LogicSystem::LoginHandler, this,
        std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
}

void LogicSystem::PostMsgToQue(std::shared_ptr<LogicNode> msg)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _msg_que.push(std::move(msg));
    if (_msg_que.size() == 1) {
        // 只在 0 -> 1 时唤醒，避免每次入队都空通知
        _consume.notify_one();
    }
}

void LogicSystem::DealMsg()
{
    for (;;) {
        std::unique_lock<std::mutex> lock(_mutex);
        _consume.wait(lock, [this]() {
            return !_msg_que.empty() || _b_stop;
        });

        if (_b_stop) {
            // 退出前把队列里剩下的消息处理完再结束
            while (!_msg_que.empty()) {
                auto msg_node = _msg_que.front();
                _msg_que.pop();
                HandleMsg(msg_node->_recvnode->_msg_id,
                          std::string(msg_node->_recvnode->_data,
                                      static_cast<std::size_t>(msg_node->_recvnode->_cur_len)),
                          msg_node->_session);
            }
            break;
        }

        auto msg_node = _msg_que.front();
        _msg_que.pop();
        lock.unlock();  // 业务处理期间不持队列锁，避免阻塞 IO 线程投递

        HandleMsg(msg_node->_recvnode->_msg_id,
                  std::string(msg_node->_recvnode->_data,
                              static_cast<std::size_t>(msg_node->_recvnode->_cur_len)),
                  msg_node->_session);
    }
}

bool LogicSystem::HandleMsg(short msg_id, const std::string& msg_data,
                            std::shared_ptr<CSession> session)
{
    auto find_iter = _fun_callbacks.find(msg_id);
    if (find_iter == _fun_callbacks.end()) {
        std::cout << "not found id [" << msg_id << "] to handle" << std::endl;
        return false;
    }
    find_iter->second(session, msg_id, msg_data);
    return true;
}

// day16：收到客户端第一包 {uid, token} 后原样回显，验证整条「收头-收体-投递-回发」链路
void LogicSystem::LoginHandler(std::shared_ptr<CSession> session, const short& msg_id,
                               const std::string& msg_data)
{
    Json::Reader reader;
    Json::Value root;
    if (!reader.parse(msg_data, root)) {
        std::cout << "parse json failed, data is " << msg_data << std::endl;
        return;
    }

    std::cout << "user login uid is " << root["uid"].asInt()
              << " user token is " << root["token"].asString() << std::endl;

    // day16 先原样回发；day17 会改成先向 StatusServer 校验 token，再回 {error, uid, token, name}
    std::string return_str = root.toStyledString();
    session->Send(return_str, msg_id);
}
