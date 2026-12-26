#include "StatusServiceImpl.h"
#include "const.h"

#include <boost/uuid/random_generator.hpp>
#include <boost/uuid/uuid.hpp>
#include <boost/uuid/uuid_io.hpp>

namespace {

std::string generate_unique_string()
{
    boost::uuids::uuid uuid = boost::uuids::random_generator()();
    return boost::uuids::to_string(uuid);
}

}  // namespace

StatusServiceImpl::StatusServiceImpl()
    : _server_index(0)
{
    auto& cfg = ConfigMgr::Inst();
    ChatServer server;
    server.host = cfg["ChatServer1"]["Host"];
    server.port = cfg["ChatServer1"]["Port"];
    _servers.push_back(server);

    server.host = cfg["ChatServer2"]["Host"];
    server.port = cfg["ChatServer2"]["Port"];
    _servers.push_back(server);
}

grpc::Status StatusServiceImpl::GetChatServer(grpc::ServerContext* context,
                                              const message::GetChatServerReq* request,
                                              message::GetChatServerRsp* reply)
{
    (void)context;
    (void)request;

    if (_servers.empty()) {
        reply->set_error(ErrorCodes::RPCFailed);
        return grpc::Status::OK;
    }

    // 轮询负载均衡：第 1 次给 ChatServer1，第 2 次给 ChatServer2，依此类推
    const int index = _server_index.fetch_add(1) % static_cast<int>(_servers.size());
    const auto& server = _servers[index];

    reply->set_host(server.host);
    reply->set_port(server.port);
    reply->set_error(ErrorCodes::Success);
    reply->set_token(generate_unique_string());
    return grpc::Status::OK;
}
