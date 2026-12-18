// ============================================================================
// day11 · MysqlDao.cpp
// ============================================================================
#include "MysqlDao.h"
#include "const.h"   // ConfigMgr::Inst()

MysqlDao::MysqlDao()
{
    auto& cfg = ConfigMgr::Inst();
    const auto& host = cfg["Mysql"]["Host"];
    const auto& port = cfg["Mysql"]["Port"];
    const auto& pwd = cfg["Mysql"]["Passwd"];
    const auto& schema = cfg["Mysql"]["Schema"];
    const auto& user = cfg["Mysql"]["User"];

    std::cout << "Mysql address: " << host << ":" << port
              << ", user=" << user << ", schema=" << schema << std::endl;
    // url 格式是 "host:port"，Connector/C++ 的 connect(url, user, pass) 直接认
    pool_.reset(new MySqlPool(host + ":" + port, user, pwd, schema, 5));
}

MysqlDao::~MysqlDao() {
    pool_->Close();
}

int MysqlDao::RegUser(const std::string& name, const std::string& email, const std::string& pwd)
{
    auto con = pool_->getConnection();
    if (con == nullptr) {
        // 连接池已关闭/初始化失败（比如 MySql 没启动）
        return -1;
    }
    try {
        // 准备调用存储过程：CALL reg_user(?,?,?,@result)
        std::unique_ptr<sql::PreparedStatement> stmt(
            con->prepareStatement("CALL reg_user(?,?,?,@result)"));
        // 设置输入参数（下标从 1 开始）
        stmt->setString(1, name);
        stmt->setString(2, email);
        stmt->setString(3, pwd);

        // 由于 PreparedStatement 不直接支持注册输出参数，用会话变量 @result 接收：
        // 先执行存储过程，再 SELECT @result 把结果取回来（同一条连接上 @result 才有效）
        stmt->execute();

        std::unique_ptr<sql::Statement> stmtResult(con->createStatement());
        std::unique_ptr<sql::ResultSet> res(
            stmtResult->executeQuery("SELECT @result AS result"));
        if (res->next()) {
            int result = res->getInt("result");
            std::cout << "RegUser result: " << result << std::endl;
            pool_->returnConnection(std::move(con));
            return result;
        }
        pool_->returnConnection(std::move(con));
        return -1;
    }
    catch (sql::SQLException& e) {
        // 必须还连接，否则池子只少不多，借满 5 次后整个服务卡死
        pool_->returnConnection(std::move(con));
        std::cerr << "SQLException: " << e.what()
                  << " (MySQL error code: " << e.getErrorCode()
                  << ", SQLState: " << e.getSQLState() << ")" << std::endl;
        return -1;
    }
}
