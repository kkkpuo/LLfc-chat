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
    // day14 · 登录成功：把聊天服务器地址、端口、token 交给上层（后续连接 ChatServer 用）
    void sigLoginSuccess(int uid, QString token, QString host, QString port);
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

private:
    void initUI();
    void initHttpHandlers();
    void showTip(QString str, bool b_ok);
    bool checkUserValid();
    bool checkPwdValid();

    Ui::LoginDialog *ui;
    // 请求 id -> 处理函数
    QMap<ReqId, std::function<void(const QJsonObject &)>> _handlers;
};

#endif // LOGINDIALOG_H
