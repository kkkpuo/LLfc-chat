#include "StatusGrpcClient.h"
#include <iostream>

StatusGrpcClient::StatusGrpcClient()
{
    auto& cfg = ConfigMgr::Inst();
    std::string host = cfg["StatusServer"]["Host"];
    std::string port = cfg["StatusServer"]["Port"];
    if (host.empty()) { host = "127.0.0.1"; }
    if (port.empty()) { port = "50052"; }

    std::cout << "StatusServer address: " << host << ":" << port << " (pool size 5)" << std::endl;
    pool_.reset(new StatusConPool(5, host, port));
}

message::GetChatServerRsp StatusGrpcClient::GetChatServer(int uid)
{
    grpc::ClientContext context;
    message::GetChatServerReq request;
    message::GetChatServerRsp reply;
    request.set_uid(uid);

    auto stub = pool_->getConnection();
    if (!stub) {
        reply.set_error(ErrorCodes::RPCFailed);
        return reply;
    }

    grpc::Status status = stub->GetChatServer(&context, request, &reply);

    // 无论成功失败都要把 Stub 还回池子
    pool_->returnConnection(std::move(stub));

    if (!status.ok()) {
        std::cerr << "GetChatServer RPC failed: " << status.error_code()
                  << " - " << status.error_message() << std::endl;
        reply.set_error(ErrorCodes::RPCFailed);
    }
    return reply;
}
