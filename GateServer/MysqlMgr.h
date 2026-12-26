#pragma once
// ============================================================================
// day11 · MysqlMgr.h —— 数据库管理者（服务层单例）
//
// LogicSystem 不直接 new MysqlDao，而是通过 MysqlMgr::GetInstance() 调，
// 保证整个进程只有一个连接池，同时给业务层一个稳定入口。
// ============================================================================
#include "const.h"
#include "MysqlDao.h"
#include "Singleton.h"

class MysqlMgr : public Singleton<MysqlMgr>
{
    friend class Singleton<MysqlMgr>;
public:
    ~MysqlMgr();
    int RegUser(const std::string& name, const std::string& email, const std::string& pwd);
    // day13 · 重置密码用
    bool CheckEmail(const std::string& name, const std::string& email);
    bool UpdatePwd(const std::string& name, const std::string& pwd);
    // day14 · 登录校验
    bool CheckPwd(const std::string& name, const std::string& pwd, UserInfo& userInfo);
private:
    MysqlMgr();
    MysqlDao _dao;
};
