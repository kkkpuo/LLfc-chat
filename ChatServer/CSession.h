#pragma once
// ============================================================================
// day16 · CSession.h —— 一条 TCP 连接（每个客户端一个对象）
//
// 负责这条连接的完整生命周期：
//   读：AsyncReadHead(4B 帧头) -> AsyncReadBody(消息体) -> 再读下一个帧头，循环往复
//   写：Send 把 SendNode 放进发送队列，队首用 async_write 发出，写完再发下一个
//   关：Close 关 socket，并通知 CServer 从会话表里移除自己
// ============================================================================
#include "const.h"
#include "MsgNode.h"

class CServer;

class CSession : public std::enable_shared_from_this<CSession>
{
public:
    CSession(net::io_context& io_context, CServer* server);
    ~CSession();

    tcp::socket& GetSocket() { return _socket; }
    std::string& GetUuid() { return _uuid; }

    // 连接建立后调用：开始异步读第一帧的头部
    void Start();

    // 发送一帧：自动加 4 字节大端帧头；线程安全（内部有发送队列 + 锁）
    void Send(const char* msg, short max_len, short msg_id);
    void Send(const std::string& msg, short msg_id);

    // 关闭连接（幂等，重复调用无副作用）
    void Close();

private:
    // 读满 total_len 字节的头部，解析出 msg_id / msg_len 后转去读包体
    void AsyncReadHead(int total_len);
    // 读满 total_len 字节的包体，投递到逻辑队列后继续读下一个头部
    void AsyncReadBody(int total_len);

    // 必须读满 maxLength 字节才回调；内部用 asyncReadLen 循环续读
    void asyncReadFull(std::size_t maxLength,
                       std::function<void(const boost::system::error_code&, std::size_t)> handler);
    // 已读 read_len 字节，还差 total_len - read_len；不足就递归续读
    void asyncReadLen(std::size_t read_len, std::size_t total_len,
                      std::function<void(const boost::system::error_code&, std::size_t)> handler);

    // 队首发送完成后的回调：弹出队首，队列非空就继续发下一帧
    void HandleWrite(const boost::system::error_code& error, std::size_t bytes_transferred);

private:
    tcp::socket _socket;
    CServer* _server;                         // 所属服务器（生命周期由 main 保证）
    std::string _uuid;                        // 连接唯一标识，用于 _sessions 表索引
    char _data[MAX_LENGTH + 1];               // 单次异步读的临时缓冲区（+1 放 '\0'）

    std::shared_ptr<MsgNode> _recv_head_node; // 收头部用的 4 字节节点
    std::shared_ptr<RecvNode> _recv_msg_node; // 当前正在收的包体节点

    std::mutex _send_lock;                    // 保护 _send_que
    std::queue<std::shared_ptr<SendNode>> _send_que;  // 待发送队列（串行化 async_write）
    std::atomic<bool> _b_close;               // 是否已关闭，防止重复 Close
};
