#ifndef GLOBAL_H
#define GLOBAL_H
#include <QWidget>
#include <QString>
#include <functional>
#include <QMetaType>
#include "QStyle"

extern std::function<void(QWidget *)> repolish;

// 请求 id，用于区分不同 http 请求的响应
enum ReqId {
    ID_GET_VARIFY_CODE = 1001, // 获取验证码
    ID_REG_USER = 1002,        // 注册用户
    ID_RESET_PWD = 1003,       // day13 · 重置密码
    ID_LOGIN_USER = 1004,      // day14 · 用户登录
    ID_CHAT_LOGIN = 1005,      // day15 · 聊天服务登录（TCP 长连接首包，服务端同号）
};

// day15 · 登录成功后 GateServer 返回的聊天服务器信息，跨界面/跨线程传递用
struct ServerInfo {
    int Uid = 0;
    QString Host;
    QString Port;
    QString Token;
};
Q_DECLARE_METATYPE(ServerInfo)

// 模块号，用于区分请求来自哪个模块
enum Modules {
    REGISTERMOD = 0,
    RESETMOD = 1,              // day13 · 重置密码模块
    LOGINMOD = 2,              // day14 · 登录模块
};

// 错误码（数值与服务端 GateServer/const.h 的 ErrorCodes 手动保持一致）
enum ErrorCodes {
    SUCCESS = 0,
    ERR_JSON = 1,
    ERR_NETWORK = 2,
    RPCFailed = 1002,       // gRPC 调用失败
    VarifyExpired = 1003,   // day11：验证码已过期（redis 取不到）
    VarifyCodeErr = 1004,   // day11：验证码错误
    UserExist = 1005,       // day11：用户名或邮箱已存在
    PasswdErr = 1006,       // day11：密码与确认密码不一致
    EmailNotMatch = 1007,   // day13：用户名与邮箱不匹配
    PasswdUpFailed = 1008,  // day13：更新密码失败
    PasswdInvalid = 1009,   // day14：用户名或密码错误
};

// day12 · 输入框校验错误类型：作为「错误提示缓存表」的 key，
// 某个错误修好后从表里删掉，再显示剩余错误里的第一条
enum TipErr {
    TIP_SUCCESS = 0,
    TIP_EMAIL_ERR = 1,
    TIP_PWD_ERR = 2,
    TIP_CONFIRM_ERR = 3,
    TIP_PWD_CONFIRM = 4,
    TIP_VARIFY_ERR = 5,
    TIP_USER_ERR = 6
};

// day12 · 可点击 Label 的逻辑状态（视觉上的 6 种状态由它嵌套 QSS 的 state 实现）
enum ClickLbState {
    Normal = 0,
    Selected = 1
};

// 网关地址前缀
extern QString gate_url_prefix;

// day14 · 密码简单异或混淆（教程写法）：以「长度 % 255」为密钥逐字符异或。
// 注意它是对称的，服务端按同样规则再异或一次即可还原明文；只能防肉眼直读，不是加密算法。
QString xorString(QString input);

#endif // GLOBAL_H
