#pragma once
// ============================================================================
// day11 · MysqlPool.h —— MySQL 连接池
//
// MySQL 服务端只认 TCP + 协议包，Connector/C++ 帮我们封装了协议，但
// sql::Connection 每次 connect 都要重新 TCP 握手 + 认证（几十毫秒），
// 每条 SQL 建一次连接既慢又把 MySQL 的 max_connections 拖爆。
// 所以启动时先建好 N 条连接放进队列，用时「借一条」、用完「还回去」，
// 和 day08 的 RPConPool、day09 的 RedisConPool 是同一个借还模型：
//   getConnection()     池空就阻塞等，Close() 后返回 nullptr
//   returnConnection()  还回队列并唤醒一个等待者
//   Close()             置位 + notify_all，让所有等待者立刻拿到 nullptr 退出
//
// 本机使用 Connector/C++ 9.7.0（D:\cppsoft\mysql_connector\...），
// 头文件在 include/jdbc，库在 lib64/vs14，DLL 在 lib64。
// ============================================================================
#include <mysql_driver.h>
#include <mysql_connection.h>
#include <cppconn/exception.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <cppconn/statement.h>

#include <atomic>
#include <condition_variable>
#include <iostream>
#include <memory>
#include <mutex>
#include <queue>
#include <string>

class MySqlPool {
public:
    MySqlPool(const std::string& url, const std::string& user,
              const std::string& pass, const std::string& schema, int poolSize)
        : url_(url), user_(user), pass_(pass), schema_(schema),
          poolSize_(poolSize), b_stop_(false) {
        try {
            for (int i = 0; i < poolSize_; ++i) {
                sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
                std::unique_ptr<sql::Connection> con(driver->connect(url_, user_, pass_));
                con->setSchema(schema_);
                pool_.push(std::move(con));
            }
            std::cout << "mysql pool init success, size=" << pool_.size() << std::endl;
            // 一条都没建成功就标记停止：否则 getConnection() 会在空队列上永久阻塞，
            // 请求线程卡死、HTTP 不回包（教程原版就有这个坑）。
            if (pool_.empty()) {
                b_stop_.store(true);
            }
        }
        catch (sql::SQLException& e) {
            // 比如 MySql 没启动、账号密码不对、schema 不存在都会走到这里
            std::cout << "mysql pool init failed: " << e.what()
                      << " (MySQL error code: " << e.getErrorCode() << ")" << std::endl;
        }
    }

    // 借一条连接；池子空阻塞等待，Close() 后返回 nullptr
    std::unique_ptr<sql::Connection> getConnection() {
        std::unique_lock<std::mutex> lock(mutex_);
        cond_.wait(lock, [this] {
            if (b_stop_) {
                return true;
            }
            return !pool_.empty();
        });
        if (b_stop_) {
            return nullptr;
        }
        std::unique_ptr<sql::Connection> con(std::move(pool_.front()));
        pool_.pop();
        return con;
    }

    // 用完归还，唤醒一个等待者
    void returnConnection(std::unique_ptr<sql::Connection> con) {
        if (con == nullptr) {
            return;
        }
        std::unique_lock<std::mutex> lock(mutex_);
        if (b_stop_) {
            return;
        }
        pool_.push(std::move(con));
        cond_.notify_one();
    }

    // 只置位 + 唤醒：让阻塞在 getConnection 的线程立刻拿到 nullptr 退出
    void Close() {
        b_stop_.store(true);
        cond_.notify_all();
    }

    ~MySqlPool() {
        Close();
        std::lock_guard<std::mutex> lock(mutex_);
        while (!pool_.empty()) {
            pool_.pop();   // unique_ptr 析构时释放 sql::Connection
        }
    }

private:
    std::string url_;
    std::string user_;
    std::string pass_;
    std::string schema_;
    int poolSize_;
    std::queue<std::unique_ptr<sql::Connection>> pool_;
    std::mutex mutex_;
    std::condition_variable cond_;
    std::atomic<bool> b_stop_;
};
