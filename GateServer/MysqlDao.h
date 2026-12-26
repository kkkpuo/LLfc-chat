#pragma once
// ============================================================================
// day11 · MysqlDao.h —— 数据访问层（DAO）
//
// 为什么单独拆一层：LogicSystem（业务逻辑）不该关心「SQL 怎么写、连接怎么借」，
// 它只想调一个「注册用户」的方法拿到 uid。MysqlDao 就是把
//   「借连接 → prepareStatement → 执行存储过程 → 取结果 → 还连接」
// 这些脏活包起来，对上层只暴露 int RegUser(name, email, pwd)。
// ============================================================================
#include <memory>
#include <string>
#include "MysqlPool.h"
#include "const.h"

class MysqlDao
{
public:
    MysqlDao();
    ~MysqlDao();
    // 返回新用户 uid（>0）；0 表示用户名/邮箱已存在；-1 表示数据库异常或连接失败
    int RegUser(const std::string& name, const std::string& email, const std::string& pwd);

    // day13 · 校验用户名与邮箱是否匹配：查不到该用户 / 邮箱不一致都返回 false
    bool CheckEmail(const std::string& name, const std::string& email);
    // day13 · 按用户名更新密码：更新成功返回 true
    bool UpdatePwd(const std::string& name, const std::string& newpwd);
    // day14 · 按用户名查密码并比对，成功时把 uid/name/email/pwd 填进 userInfo
    bool CheckPwd(const std::string& name, const std::string& pwd, UserInfo& userInfo);

private:
    std::unique_ptr<MySqlPool> pool_;
};
