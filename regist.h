#ifndef REGIST_H
#define REGIST_H

#include <QDialog>
#include <QRegularExpression>
#include <QMap>
#include <QString>
#include <QJsonObject>
#include <functional>
#include "global.h"

class QTimer;

namespace Ui {
class regist;
}

class regist : public QDialog
{
    Q_OBJECT

public:
    explicit regist(QWidget *parent = nullptr);
    ~regist();

signals:
    // day12 · 请求主窗口切回登录界面
    void sigSwitchLogin();

private slots:
    void on_pushButton_Gain_clicked();
    // day11 · 「确定」按钮：校验输入并发送注册请求
    void on_pushButton_Verify_clicked();
    // 注册模块 http 响应处理槽
    void slot_reg_mod_finish(ReqId id, QString res, ErrorCodes err);
    // day12 · 倒计时结束 / 手动返回 / 取消：回到登录界面
    void on_return_btn_clicked();
    void on_pushButton_Cancel_clicked();
    void showTip(QString str, bool cof);

private:
    // 初始化 http 请求的处理函数
    void initHttpHandlers();
    // day12 · 初始化输入框校验、密码显隐、倒计时定时器
    void initUI();

    // day12 · 错误提示缓存表：每次只显示一条
    void AddTipErr(TipErr te, QString tips);
    void DelTipErr(TipErr te);
    bool checkUserValid();
    bool checkEmailValid();
    bool checkPassValid();
    bool checkConfirmValid();
    bool checkVarifyValid();

    // day12 · 注册成功页与倒计时
    void ChangeTipPage();
    void updateCountdownTip();

    Ui::regist *ui;
    // 请求 id -> 处理函数，收到回包后按 id 分派
    QMap<ReqId, std::function<void(const QJsonObject &)>> _handlers;
    // 错误类型 -> 提示文本
    QMap<TipErr, QString> _tip_errs;
    QTimer *_countdown_timer;
    int _countdown;
};

#endif // REGIST_H
