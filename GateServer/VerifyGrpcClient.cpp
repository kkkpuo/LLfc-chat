// ============================================================================
// day08 · VerifyGrpcClient.cpp
// ============================================================================
#include "VerifyGrpcClient.h"

#include <iostream>

VerifyGrpcClient::VerifyGrpcClient()
{
    // day08：配置改为单例 ConfigMgr::Inst()
    auto& cfg = ConfigMgr::Inst();
    std::string host = cfg["VarifyServer"]["Host"];
    std::string port = cfg["VarifyServer"]["Port"];
    if (host.empty()) { host = "127.0.0.1"; }
    if (port.empty()) { port = "50051"; }

    std::cout << "VarifyServer address: " << host << ":" << port << " (pool size 5)" << std::endl;
    pool_.reset(new RPConPool(5, host, port));
}

message::GetVarifyRsp VerifyGrpcClient::GetVarifyCode(std::string email)
{
    grpc::ClientContext context;
    message::GetVarifyReq  request;
    message::GetVarifyRsp  reply;
    request.set_email(email);

    // 借一个 Stub；池子已关闭时 getConnection 返回 nullptr（教程原文没判空会崩）
    auto stub = pool_->getConnection();
    if (!stub) {
        reply.set_error(ErrorCodes::RPCFailed);
        return reply;
    }

    grpc::Status status = stub->GetVarifyCode(&context, request, &reply);

    // 无论成功失败都要把 Stub 还回池子，否则池子会越用越少
    pool_->returnConnection(std::move(stub));

    if (!status.ok()) {
        std::cerr << "GetVarifyCode RPC failed: " << status.error_code()
                  << " - " << status.error_message() << std::endl;
        reply.set_error(ErrorCodes::RPCFailed);
    }
    return reply;
}
