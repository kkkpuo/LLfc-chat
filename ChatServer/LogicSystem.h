#pragma once
// ============================================================================
// day16 · LogicSystem.h —— 逻辑层（单例）
//
// IO 线程只负责收字节并拼成完整一帧，然后包成 LogicNode 丢进队列；
// LogicSystem 自己有一个工作线程从队列取消息、按 msg_id 查回调表处理。
// 这样业务处理不会阻塞网络 IO，也保证同一时刻只有一个线程碰业务数据。
// ============================================================================
#include "const.h"
#include "Singleton.h"
#include "CSession.h"

// 投递给逻辑层的任务：哪条连接 + 收到的完整包体节点
class LogicNode
{
    friend class LogicSystem;

public:
    LogicNode(std::shared_ptr<CSession> session, std::shared_ptr<RecvNode> recvnode)
        : _session(std::move(session)), _recvnode(std::move(recvnode)) {}

private:
    std::shared_ptr<CSession> _session;
    std::shared_ptr<RecvNode> _recvnode;
};

class LogicSystem : public Singleton<LogicSystem>
{
    friend class Singleton<LogicSystem>;

public:
    ~LogicSystem();

    // 由 CSession 的 IO 回调调用：入队并唤醒工作线程
    void PostMsgToQue(std::shared_ptr<LogicNode> msg);

private:
    LogicSystem();

    // 工作线程主循环：等队列非空 / 停止标志 -> 取任务 -> 按 msg_id 分发
    void DealMsg();
    void RegisterCallBacks();
    bool HandleMsg(short msg_id, const std::string& msg_data, std::shared_ptr<CSession> session);

    // day16：只做回显，验证收包链路通；day17 再接入 StatusServer 做 token 校验
    void LoginHandler(std::shared_ptr<CSession> session, const short& msg_id, const std::string& msg_data);

private:
    std::thread _worker_thread;
    std::queue<std::shared_ptr<LogicNode>> _msg_que;
    std::mutex _mutex;
    std::condition_variable _consume;
    bool _b_stop;

    // 消息 ID -> 处理函数
    std::map<short, std::function<void(std::shared_ptr<CSession>, const short&, const std::string&)>> _fun_callbacks;
};
