#pragma once
// ============================================================================
// day14 · StatusServiceImpl.h —— 状态服务的业务实现
// 作用：GateServer 登录成功后问它「这个 uid 该连哪台 ChatServer」，
// 它从配置里的 ChatServer 列表轮询选一台，并生成一个 token 一并返回。
// ============================================================================
#include <grpcpp/grpcpp.h>
#include "message.grpc.pb.h"

#include <atomic>
#include <string>
#include <vector>

struct ChatServer {
    std::string host;
    std::string port;
};

class StatusServiceImpl final : public message::StatusService::Service
{
public:
    StatusServiceImpl();

    grpc::Status GetChatServer(grpc::ServerContext* context,
                               const message::GetChatServerReq* request,
                               message::GetChatServerRsp* reply) override;

private:
    std::vector<ChatServer> _servers;
    std::atomic<int> _server_index;
};
