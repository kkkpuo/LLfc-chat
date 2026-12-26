#pragma once
// ============================================================================
// day14 · StatusGrpcClient.h —— 访问 StatusServer 的 gRPC 客户端 + Stub 连接池
// 和 day08 的 VerifyGrpcClient 同一个套路：预建 5 个 Stub，借/还配对。
// ============================================================================
#include <grpcpp/grpcpp.h>
#include "message.grpc.pb.h"
#include "const.h"
#include "Singleton.h"

#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <queue>
#include <string>

class StatusConPool {
public:
    StatusConPool(std::size_t poolSize, std::string host, std::string port)
        : poolSize_(poolSize), host_(std::move(host)), port_(std::move(port)), b_stop_(false) {
        for (std::size_t i = 0; i < poolSize_; ++i) {
            std::shared_ptr<grpc::Channel> channel = grpc::CreateChannel(
                host_ + ":" + port_, grpc::InsecureChannelCredentials());
            connections_.push(message::StatusService::NewStub(channel));
        }
    }

    ~StatusConPool() {
        std::lock_guard<std::mutex> lock(mutex_);
        Close();
        while (!connections_.empty()) {
            connections_.pop();
        }
    }

    // 池空阻塞等待；池子关闭返回 nullptr
    std::unique_ptr<message::StatusService::Stub> getConnection() {
        std::unique_lock<std::mutex> lock(mutex_);
        cond_.wait(lock, [this] {
            return b_stop_ || !connections_.empty();
        });
        if (b_stop_) {
            return nullptr;
        }
        auto stub = std::move(connections_.front());
        connections_.pop();
        return stub;
    }

    void returnConnection(std::unique_ptr<message::StatusService::Stub> stub) {
        if (!stub) {
            return;
        }
        std::lock_guard<std::mutex> lock(mutex_);
        if (b_stop_) {
            return;
        }
        connections_.push(std::move(stub));
        cond_.notify_one();
    }

    void Close() {
        b_stop_ = true;
        cond_.notify_all();
    }

private:
    std::atomic<bool> b_stop_;
    std::size_t poolSize_;
    std::string host_;
    std::string port_;
    std::queue<std::unique_ptr<message::StatusService::Stub>> connections_;
    std::mutex mutex_;
    std::condition_variable cond_;
};

class StatusGrpcClient : public Singleton<StatusGrpcClient>
{
    friend class Singleton<StatusGrpcClient>;

public:
    // 同步一元 RPC：给 uid，拿回 error / host / port / token
    message::GetChatServerRsp GetChatServer(int uid);

private:
    StatusGrpcClient();
    std::unique_ptr<StatusConPool> pool_;
};
