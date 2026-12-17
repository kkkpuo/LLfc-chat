#pragma once
// ============================================================================
// day09 · RedisMgr.h —— Redis 连接池 + 操作封装
//
// Redis 本身只认 RESP 协议（一串文本命令走 TCP），hiredis 帮我们把 TCP 收发
// 和协议解析包好了，但它的 API 是 C 风格：
//     redisReply* r = (redisReply*)redisCommand(ctx, "GET %s", key);
//     ...判断 r->type... 最后 freeReplyObject(r);
// 每条命令都要重复这套样板，还容易漏掉 freeReplyObject 造成内存泄漏。
// 所以这里再包一层 RedisMgr：
//   - 单例：全局只有一个，通过 RedisMgr::GetInstance() 获取；
//   - 连接池：构造时按配置建好 5 条连接，每个操作「借一条 → 发命令 → 还回去」；
//   - 对外只暴露 bool / string：成功失败用它判断即可，不暴露 redisReply。
// ============================================================================
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4200)  // hiredis sds.h 的柔性数组扩展，第三方头文件噪音
#endif
#include <hiredis.h>
#if defined(_MSC_VER)
#pragma warning(pop)
#endif

#include "const.h"
#include "Singleton.h"

#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <queue>
#include <string>

// ----------------------------------------------------------------------------
// 连接池：预先建好 N 条已 AUTH 的 redisContext，借还模型（和 day08 的 RPConPool 同构）
// ----------------------------------------------------------------------------
class RedisConPool {
public:
    RedisConPool(std::size_t poolSize, const char* host, int port, const char* pwd)
        : poolSize_(poolSize), host_(host), port_(port) {
        for (std::size_t i = 0; i < poolSize_; ++i) {
            redisContext* context = redisConnect(host_, port_);
            if (context == nullptr || context->err != 0) {
                std::cout << "redis connect error: "
                          << (context ? context->errstr : "context is null") << std::endl;
                if (context != nullptr) {
                    redisFree(context);
                }
                continue;
            }

            // 建连后就认证，池子里的连接全部是「已登录」状态，上层不用再管 AUTH
            redisReply* reply = (redisReply*)redisCommand(context, "AUTH %s", pwd);
            if (reply == nullptr || reply->type == REDIS_REPLY_ERROR) {
                std::cout << "redis auth failed" << std::endl;
                if (reply != nullptr) {
                    freeReplyObject(reply);
                }
                redisFree(context);
                continue;
            }
            freeReplyObject(reply);
            connections_.push(context);
        }
        if (connections_.empty()) {
            std::cout << "[RedisConPool] no available connection, check config.ini [Redis]" << std::endl;
        }
    }

    ~RedisConPool() {
        Close();
        std::lock_guard<std::mutex> lock(mutex_);
        while (!connections_.empty()) {
            redisFree(connections_.front());
            connections_.pop();
        }
    }

    // 借一条连接：池子空就阻塞等，池子关闭返回 nullptr
    redisContext* getConnection() {
        std::unique_lock<std::mutex> lock(mutex_);
        cond_.wait(lock, [this] {
            return b_stop_.load() || !connections_.empty();
        });
        if (b_stop_.load()) {
            return nullptr;
        }
        redisContext* context = connections_.front();
        connections_.pop();
        return context;
    }

    // 用完归还，唤醒一个等待者
    void returnConnection(redisContext* context) {
        if (context == nullptr) {
            return;
        }
        std::lock_guard<std::mutex> lock(mutex_);
        if (b_stop_.load()) {
            return;
        }
        connections_.push(context);
        cond_.notify_one();
    }

    // 只置位 + 唤醒：让阻塞在 getConnection 的线程立刻拿到 nullptr 退出
    void Close() {
        b_stop_.store(true);
        cond_.notify_all();
    }

private:
    std::size_t poolSize_;
    const char* host_;
    int port_;
    std::queue<redisContext*> connections_;
    std::mutex mutex_;
    std::condition_variable cond_;
    std::atomic<bool> b_stop_{ false };
};

// ----------------------------------------------------------------------------
// RedisMgr：单例 + 操作封装
// ----------------------------------------------------------------------------
class RedisMgr : public Singleton<RedisMgr>,
                 public std::enable_shared_from_this<RedisMgr>
{
    friend class Singleton<RedisMgr>;

public:
    ~RedisMgr();

    // 字符串键值
    bool Get(const std::string& key, std::string& value);
    bool Set(const std::string& key, const std::string& value);
    // 列表（LPush 头插 / RPush 尾插；LPop 取头 / RPop 取尾）
    bool LPush(const std::string& key, const std::string& value);
    bool LPop(const std::string& key, std::string& value);
    bool RPush(const std::string& key, const std::string& value);
    bool RPop(const std::string& key, std::string& value);
    // 哈希表（field -> value）
    bool HSet(const std::string& key, const std::string& hkey, const std::string& value);
    bool HSet(const char* key, const char* hkey, const char* hvalue, size_t hvaluelen);
    std::string HGet(const std::string& key, const std::string& hkey);
    // 通用
    bool Del(const std::string& key);
    bool ExistsKey(const std::string& key);
    void Close();

private:
    RedisMgr();   // 只由 Singleton 调用；构造时按 config.ini [Redis] 建池

    std::unique_ptr<RedisConPool> _con_pool;
};
