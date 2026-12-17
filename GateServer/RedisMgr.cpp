// ============================================================================
// day09 · RedisMgr.cpp
//
// 所有方法都是同一个套路：
//   auto connect = _con_pool->getConnection();   // 借连接
//   if (connect == nullptr) return false;        // 池子已关闭
//   redisReply* reply = (redisReply*)redisCommand(...);  // 发命令
//   ...根据 reply->type 判断成功失败...
//   freeReplyObject(reply);                      // 释放回复对象
//   _con_pool->returnConnection(connect);        // 还连接
// 任何一个分支都不能漏掉「还连接」，否则池子里的连接只少不多，用几次就卡死。
// ============================================================================
#include "RedisMgr.h"

#include <cstring>
#include <iostream>

RedisMgr::RedisMgr()
{
    auto& cfg = ConfigMgr::Inst();
    std::string host = cfg["Redis"]["Host"];
    std::string port = cfg["Redis"]["Port"];
    std::string pwd  = cfg["Redis"]["Passwd"];
    if (host.empty()) { host = "127.0.0.1"; }
    if (port.empty()) { port = "6380"; }

    std::cout << "Redis address: " << host << ":" << port << " (pool size 5)" << std::endl;
    _con_pool.reset(new RedisConPool(5, host.c_str(), std::atoi(port.c_str()), pwd.c_str()));
}

RedisMgr::~RedisMgr()
{
    Close();
}

void RedisMgr::Close()
{
    if (_con_pool) {
        _con_pool->Close();
    }
}

bool RedisMgr::Get(const std::string& key, std::string& value)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }
    redisReply* reply = (redisReply*)redisCommand(connect, "GET %s", key.c_str());
    if (reply == nullptr || reply->type != REDIS_REPLY_STRING) {
        std::cout << "[ GET " << key << " ] failed" << std::endl;
        if (reply != nullptr) {
            freeReplyObject(reply);
        }
        _con_pool->returnConnection(connect);
        return false;
    }

    value = reply->str;
    freeReplyObject(reply);
    _con_pool->returnConnection(connect);
    std::cout << "Succeed to execute command [ GET " << key << " ]" << std::endl;
    return true;
}

bool RedisMgr::Set(const std::string& key, const std::string& value)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }
    redisReply* reply = (redisReply*)redisCommand(connect, "SET %s %s", key.c_str(), value.c_str());
    if (reply == nullptr) {
        std::cout << "Execut command [ SET " << key << " " << value << " ] failure !" << std::endl;
        _con_pool->returnConnection(connect);
        return false;
    }
    if (!(reply->type == REDIS_REPLY_STATUS &&
          (strcmp(reply->str, "OK") == 0 || strcmp(reply->str, "ok") == 0))) {
        std::cout << "Execut command [ SET " << key << " " << value << " ] failure !" << std::endl;
        freeReplyObject(reply);
        _con_pool->returnConnection(connect);
        return false;
    }
    freeReplyObject(reply);
    _con_pool->returnConnection(connect);
    std::cout << "Execut command [ SET " << key << " " << value << " ] success !" << std::endl;
    return true;
}

bool RedisMgr::LPush(const std::string& key, const std::string& value)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }
    redisReply* reply = (redisReply*)redisCommand(connect, "LPUSH %s %s", key.c_str(), value.c_str());
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER || reply->integer <= 0) {
        std::cout << "Execut command [ LPUSH " << key << " " << value << " ] failure !" << std::endl;
        if (reply != nullptr) {
            freeReplyObject(reply);
        }
        _con_pool->returnConnection(connect);
        return false;
    }
    freeReplyObject(reply);
    _con_pool->returnConnection(connect);
    std::cout << "Execut command [ LPUSH " << key << " " << value << " ] success !" << std::endl;
    return true;
}

bool RedisMgr::LPop(const std::string& key, std::string& value)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }
    redisReply* reply = (redisReply*)redisCommand(connect, "LPOP %s", key.c_str());
    if (reply == nullptr || reply->type == REDIS_REPLY_NIL || reply->str == nullptr) {
        std::cout << "Execut command [ LPOP " << key << " ] failure !" << std::endl;
        if (reply != nullptr) {
            freeReplyObject(reply);
        }
        _con_pool->returnConnection(connect);
        return false;
    }
    value = reply->str;
    freeReplyObject(reply);
    _con_pool->returnConnection(connect);
    std::cout << "Execut command [ LPOP " << key << " ] success !" << std::endl;
    return true;
}

bool RedisMgr::RPush(const std::string& key, const std::string& value)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }
    redisReply* reply = (redisReply*)redisCommand(connect, "RPUSH %s %s", key.c_str(), value.c_str());
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER || reply->integer <= 0) {
        std::cout << "Execut command [ RPUSH " << key << " " << value << " ] failure !" << std::endl;
        if (reply != nullptr) {
            freeReplyObject(reply);
        }
        _con_pool->returnConnection(connect);
        return false;
    }
    freeReplyObject(reply);
    _con_pool->returnConnection(connect);
    std::cout << "Execut command [ RPUSH " << key << " " << value << " ] success !" << std::endl;
    return true;
}

bool RedisMgr::RPop(const std::string& key, std::string& value)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }
    redisReply* reply = (redisReply*)redisCommand(connect, "RPOP %s", key.c_str());
    if (reply == nullptr || reply->type == REDIS_REPLY_NIL || reply->str == nullptr) {
        std::cout << "Execut command [ RPOP " << key << " ] failure !" << std::endl;
        if (reply != nullptr) {
            freeReplyObject(reply);
        }
        _con_pool->returnConnection(connect);
        return false;
    }
    value = reply->str;
    freeReplyObject(reply);
    _con_pool->returnConnection(connect);
    std::cout << "Execut command [ RPOP " << key << " ] success !" << std::endl;
    return true;
}

bool RedisMgr::HSet(const std::string& key, const std::string& hkey, const std::string& value)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }
    redisReply* reply = (redisReply*)redisCommand(connect, "HSET %s %s %s",
                                                  key.c_str(), hkey.c_str(), value.c_str());
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER) {
        std::cout << "Execut command [ HSet " << key << " " << hkey << " " << value << " ] failure !" << std::endl;
        if (reply != nullptr) {
            freeReplyObject(reply);
        }
        _con_pool->returnConnection(connect);
        return false;
    }
    freeReplyObject(reply);
    _con_pool->returnConnection(connect);
    std::cout << "Execut command [ HSet " << key << " " << hkey << " " << value << " ] success !" << std::endl;
    return true;
}

// 二进制安全的 HSET：value 里可能带 '\0'，所以显式给出长度，用 redisCommandArgv
bool RedisMgr::HSet(const char* key, const char* hkey, const char* hvalue, size_t hvaluelen)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }
    const char* argv[4] = { "HSET", key, hkey, hvalue };
    size_t argvlen[4]   = { 4, strlen(key), strlen(hkey), hvaluelen };
    redisReply* reply = (redisReply*)redisCommandArgv(connect, 4, argv, argvlen);
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER) {
        std::cout << "Execut command [ HSet " << key << " " << hkey << " ] failure !" << std::endl;
        if (reply != nullptr) {
            freeReplyObject(reply);
        }
        _con_pool->returnConnection(connect);
        return false;
    }
    freeReplyObject(reply);
    _con_pool->returnConnection(connect);
    std::cout << "Execut command [ HSet " << key << " " << hkey << " ] success !" << std::endl;
    return true;
}

std::string RedisMgr::HGet(const std::string& key, const std::string& hkey)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return "";
    }
    const char* argv[3] = { "HGET", key.c_str(), hkey.c_str() };
    size_t argvlen[3]   = { 4, key.length(), hkey.length() };
    redisReply* reply = (redisReply*)redisCommandArgv(connect, 3, argv, argvlen);
    if (reply == nullptr || reply->type == REDIS_REPLY_NIL) {
        std::cout << "Execut command [ HGet " << key << " " << hkey << " ] failure !" << std::endl;
        if (reply != nullptr) {
            freeReplyObject(reply);
        }
        _con_pool->returnConnection(connect);
        return "";
    }

    std::string value = reply->str;
    freeReplyObject(reply);
    _con_pool->returnConnection(connect);
    std::cout << "Execut command [ HGet " << key << " " << hkey << " ] success !" << std::endl;
    return value;
}

bool RedisMgr::Del(const std::string& key)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }
    redisReply* reply = (redisReply*)redisCommand(connect, "DEL %s", key.c_str());
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER) {
        std::cout << "Execut command [ Del " << key << " ] failure !" << std::endl;
        if (reply != nullptr) {
            freeReplyObject(reply);
        }
        _con_pool->returnConnection(connect);
        return false;
    }
    // 注意：DEL 一个不存在的 key 也返回整数 0（type 合法），按「命令执行成功」算 true
    freeReplyObject(reply);
    _con_pool->returnConnection(connect);
    std::cout << "Execut command [ Del " << key << " ] success !" << std::endl;
    return true;
}

bool RedisMgr::ExistsKey(const std::string& key)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }
    redisReply* reply = (redisReply*)redisCommand(connect, "exists %s", key.c_str());
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER || reply->integer == 0) {
        std::cout << "Not Found [ Key " << key << " ] !" << std::endl;
        if (reply != nullptr) {
            freeReplyObject(reply);
        }
        _con_pool->returnConnection(connect);
        return false;
    }
    freeReplyObject(reply);
    _con_pool->returnConnection(connect);
    std::cout << "Found [ Key " << key << " ] exists !" << std::endl;
    return true;
}
