// ============================================================================
// day16 · CSession.cpp —— 单条连接的异步读写与关闭
// ============================================================================
#include "CSession.h"
#include "CServer.h"
#include "LogicSystem.h"

#include <boost/asio.hpp>
#include <iostream>

namespace {
// 发送队列上限：对端一直不读导致堆积时，超过上限就丢弃后续消息，防止内存无限涨
constexpr int MAX_SEND_QUE = 1000;
}

CSession::CSession(net::io_context& io_context, CServer* server)
    : _socket(io_context),
      _server(server),
      _b_close(false)
{
    boost::uuids::uuid a_uuid = boost::uuids::random_generator()();
    _uuid = boost::uuids::to_string(a_uuid);

    _recv_head_node = std::make_shared<MsgNode>(HEAD_TOTAL_LEN);
    ::memset(_data, 0, sizeof(_data));
}

CSession::~CSession()
{
    Close();
    std::cout << "~CSession destruct, uuid is " << _uuid << std::endl;
}

void CSession::Start()
{
    AsyncReadHead(HEAD_TOTAL_LEN);
}

// ---------------------------------------------------------------------------
// 读：先读满 4 字节帧头 -> 解析 id 和 len -> 再读满 len 字节包体 -> 再读下一个头
// ---------------------------------------------------------------------------
void CSession::AsyncReadHead(int total_len)
{
    auto self = shared_from_this();
    asyncReadFull(HEAD_TOTAL_LEN,
        [self, this](const boost::system::error_code& ec, std::size_t bytes_transfered) {
            try {
                if (ec) {
                    std::cout << "handle read failed, error is " << ec.what() << std::endl;
                    Close();
                    _server->ClearSession(_uuid);
                    return;
                }

                if (bytes_transfered < HEAD_TOTAL_LEN) {
                    std::cout << "read length not match, read [" << bytes_transfered
                              << "] , total [" << HEAD_TOTAL_LEN << "]" << std::endl;
                    Close();
                    _server->ClearSession(_uuid);
                    return;
                }

                _recv_head_node->Clear();
                ::memcpy(_recv_head_node->_data, _data, bytes_transfered);

                // 前 2 字节是消息 ID，网络字节序转本地字节序
                short msg_id = 0;
                ::memcpy(&msg_id, _recv_head_node->_data, HEAD_ID_LEN);
                msg_id = static_cast<short>(boost::asio::detail::socket_ops::network_to_host_short(
                    static_cast<unsigned short>(msg_id)));
                std::cout << "msg_id is " << msg_id << std::endl;

                // 消息 ID 非法：直接断开并清理会话（教程只 ClearSession，这里补上 Close 防止 socket 泄漏）
                if (msg_id <= 0 || msg_id > MAX_LENGTH) {
                    std::cout << "invalid msg_id is " << msg_id << std::endl;
                    Close();
                    _server->ClearSession(_uuid);
                    return;
                }

                // 后 2 字节是消息体长度，同样转本地字节序
                short msg_len = 0;
                ::memcpy(&msg_len, _recv_head_node->_data + HEAD_ID_LEN, HEAD_DATA_LEN);
                msg_len = static_cast<short>(boost::asio::detail::socket_ops::network_to_host_short(
                    static_cast<unsigned short>(msg_len)));
                std::cout << "msg_len is " << msg_len << std::endl;

                // 长度非法（负数说明超过 short 上限，或者超过协议上限）
                if (msg_len < 0 || msg_len > MAX_LENGTH) {
                    std::cout << "invalid data length is " << msg_len << std::endl;
                    Close();
                    _server->ClearSession(_uuid);
                    return;
                }

                _recv_msg_node = std::make_shared<RecvNode>(msg_len, msg_id);
                AsyncReadBody(msg_len);
            }
            catch (std::exception& e) {
                std::cout << "Exception code is " << e.what() << std::endl;
            }
        });
}

void CSession::AsyncReadBody(int total_len)
{
    auto self = shared_from_this();
    asyncReadFull(total_len,
        [self, this, total_len](const boost::system::error_code& ec, std::size_t bytes_transfered) {
            try {
                if (ec) {
                    std::cout << "handle read failed, error is " << ec.what() << std::endl;
                    Close();
                    _server->ClearSession(_uuid);
                    return;
                }

                if (bytes_transfered < static_cast<std::size_t>(total_len)) {
                    std::cout << "read length not match, read [" << bytes_transfered
                              << "] , total [" << total_len << "]" << std::endl;
                    Close();
                    _server->ClearSession(_uuid);
                    return;
                }

                ::memcpy(_recv_msg_node->_data, _data, bytes_transfered);
                _recv_msg_node->_cur_len += static_cast<short>(bytes_transfered);
                _recv_msg_node->_data[_recv_msg_node->_total_len] = '\0';
                std::cout << "receive data is " << _recv_msg_node->_data << std::endl;

                // 把完整的一帧投递给逻辑层（逻辑层在独立线程里处理，不阻塞 IO 线程）
                LogicSystem::GetInstance()->PostMsgToQue(
                    std::make_shared<LogicNode>(shared_from_this(), _recv_msg_node));

                // 继续读下一个帧头，形成「读头 -> 读体 -> 读头」的循环
                AsyncReadHead(HEAD_TOTAL_LEN);
            }
            catch (std::exception& e) {
                std::cout << "Exception code is " << e.what() << std::endl;
            }
        });
}

// 读满 maxLength 字节：先把缓冲区清零，再从偏移 0 开始读
void CSession::asyncReadFull(std::size_t maxLength,
                             std::function<void(const boost::system::error_code&, std::size_t)> handler)
{
    ::memset(_data, 0, sizeof(_data));
    asyncReadLen(0, maxLength, handler);
}

// TCP 是字节流：async_read_some 可能只读到一半，必须循环续读直到凑够 total_len
void CSession::asyncReadLen(std::size_t read_len, std::size_t total_len,
                            std::function<void(const boost::system::error_code&, std::size_t)> handler)
{
    auto self = shared_from_this();
    _socket.async_read_some(
        boost::asio::buffer(_data + read_len, total_len - read_len),
        [read_len, total_len, handler, self](const boost::system::error_code& ec, std::size_t bytesTransfered) {
            if (ec) {
                handler(ec, read_len + bytesTransfered);
                return;
            }

            if (read_len + bytesTransfered >= total_len) {
                handler(ec, read_len + bytesTransfered);
                return;
            }

            // 没出错但还没读够，继续读剩下的字节
            self->asyncReadLen(read_len + bytesTransfered, total_len, handler);
        });
}

// ---------------------------------------------------------------------------
// 写：发送队列串行化 async_write，避免多线程同时写同一个 socket 导致数据交错
// ---------------------------------------------------------------------------
void CSession::Send(const char* msg, short max_len, short msg_id)
{
    std::lock_guard<std::mutex> lock(_send_lock);
    if (_send_que.size() >= MAX_SEND_QUE) {
        std::cout << "send queue is full, drop message, msg_id is " << msg_id << std::endl;
        return;
    }

    _send_que.push(std::make_shared<SendNode>(msg, max_len, msg_id));
    if (_send_que.size() > 1) {
        // 前面还有消息在发，等 HandleWrite 发完队首后自动接着发这一条
        return;
    }

    auto node = _send_que.front();
    boost::asio::async_write(
        _socket,
        boost::asio::buffer(node->_data, static_cast<std::size_t>(node->_total_len)),
        [this, self = shared_from_this(), node](const boost::system::error_code& ec, std::size_t bytes) {
            HandleWrite(ec, bytes);
        });
}

void CSession::Send(const std::string& msg, short msg_id)
{
    // 单帧消息体不能超过协议上限（短包），超长直接拒绝，避免帧头长度字段溢出
    if (msg.size() > MAX_LENGTH) {
        std::cout << "message too large to send, size is " << msg.size() << std::endl;
        return;
    }
    Send(msg.data(), static_cast<short>(msg.size()), msg_id);
}

void CSession::HandleWrite(const boost::system::error_code& error, std::size_t bytes_transferred)
{
    (void)bytes_transferred;

    if (error) {
        std::cout << "handle write failed, error is " << error.what() << std::endl;
        Close();
        _server->ClearSession(_uuid);
        return;
    }

    std::lock_guard<std::mutex> lock(_send_lock);
    if (!_send_que.empty()) {
        _send_que.pop();
    }

    if (!_send_que.empty()) {
        auto node = _send_que.front();
        boost::asio::async_write(
            _socket,
            boost::asio::buffer(node->_data, static_cast<std::size_t>(node->_total_len)),
            [this, self = shared_from_this(), node](const boost::system::error_code& ec, std::size_t bytes) {
                HandleWrite(ec, bytes);
            });
    }
}

void CSession::Close()
{
    if (_b_close.exchange(true)) {
        return;
    }

    boost::system::error_code ec;
    _socket.shutdown(tcp::socket::shutdown_both, ec);
    _socket.close(ec);

    {
        std::lock_guard<std::mutex> lock(_send_lock);
        while (!_send_que.empty()) {
            _send_que.pop();
        }
    }

    std::cout << "session close, uuid is " << _uuid << std::endl;
}
