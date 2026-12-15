#pragma once
// ============================================================================
// day08 · VerifyGrpcClient.h —— gRPC 客户端 + Stub 连接池
//
// Stub 本身线程安全、可复用，但一个 Stub 上并发调用多了会排队；
// 这里预先建 5 个 Stub，用的时候从池子借一个，用完还回去（借/还配对）。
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

class RPConPool {
public:
    RPConPool(std::size_t poolSize, std::string host, std::string port)
        : poolSize_(poolSize), host_(std::move(host)), port_(std::move(port)), b_stop_(false) {
        for (std::size_t i = 0; i < poolSize_; ++i) {
            std::shared_ptr<grpc::Channel> channel = grpc::CreateChannel(
                host_ + ":" + port_, grpc::InsecureChannelCredentials());
            connections_.push(message::VarifyService::NewStub(channel));
        }
    }

    ~RPConPool() {
        std::lock_guard<std::mutex> lock(mutex_);
        Close();
        while (!connections_.empty()) {
            connections_.pop();
        }
    }

    // 池子空时阻塞等待，直到有人还 Stub；池子关闭返回 nullptr
    std::unique_ptr<message::VarifyService::Stub> getConnection() {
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

    void returnConnection(std::unique_ptr<message::VarifyService::Stub> stub) {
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
    std::queue<std::unique_ptr<message::VarifyService::Stub>> connections_;
    std::mutex mutex_;
    std::condition_variable cond_;
};

class VerifyGrpcClient : public Singleton<VerifyGrpcClient>
{
    friend class Singleton<VerifyGrpcClient>;

public:
    // 同步一元 RPC：给 email，拿回 error / email / code
    message::GetVarifyRsp GetVarifyCode(std::string email);

private:
    VerifyGrpcClient();   // 构造时建池；地址从 ConfigMgr::Inst() 读

    std::unique_ptr<RPConPool> pool_;
};
