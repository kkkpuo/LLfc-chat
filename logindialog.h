#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>
#include <QMap>
#include <QString>
#include <QJsonObject>
#include <functional>
#include "global.h"

namespace Ui {
class LoginDialog;
}

class LoginDialog : public QDialog
{
    Q_OBJECT
signals:
    void switchRegist();
    // day13 · 点击「忘记密码」请求切到重置界面
    void switchReset();
    // day15 · 登录成功：请求 TcpMgr 连接 GateServer 返回的聊天服务器
    void sig_connect_tcp(ServerInfo si);
public:
    explicit LoginDialog(QWidget *parent = nullptr);
    ~LoginDialog();

private slots:
    void on_btn_regist_clicked();
    void slot_forget_pwd();
    // day14 · 登录按钮：校验后发 /user_login
    void on_btn_login_clicked();
    // day14 · 登录模块 http 回包
    void slot_login_mod_finish(ReqId id, QString res, ErrorCodes err);
    // day15 · TcpMgr 连接聊天服务器的结果：成功就发聊天登录包，失败提示
    void slot_tcp_con_finish(bool bsuccess);

private:
    void initUI();
    void initHttpHandlers();
    void showTip(QString str, bool b_ok);
    void enableBtn(bool enabled);
    bool checkUserValid();
    bool checkPwdValid();

    Ui::LoginDialog *ui;
    // 请求 id -> 处理函数
    QMap<ReqId, std::function<void(const QJsonObject &)>> _handlers;
    // day15 · 登录成功后拿到，等 TCP 连上聊天服务器后随登录包一起发出去
    int _uid = 0;
    QString _token;
};

#endif // LOGINDIALOG_H
