#ifndef RESETDIALOG_H
#define RESETDIALOG_H

#include <QDialog>
#include <QMap>
#include <QString>
#include <QJsonObject>
#include <functional>
#include "global.h"

namespace Ui {
class ResetDialog;
}

// day13 · 重置密码界面：校验用户名/邮箱/新密码/验证码后调 /reset_pwd
class ResetDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ResetDialog(QWidget *parent = nullptr);
    ~ResetDialog();

signals:
    // 请求主窗口切回登录界面
    void sigSwitchLogin();

private slots:
    void on_varify_btn_clicked();
    void on_sure_btn_clicked();
    void on_cancel_btn_clicked();
    void slot_reset_mod_finish(ReqId id, QString res, ErrorCodes err);

private:
    void initUI();
    void initHttpHandlers();
    void showTip(QString str, bool b_ok);
    void AddTipErr(TipErr te, QString tips);
    void DelTipErr(TipErr te);
    bool checkUserValid();
    bool checkEmailValid();
    bool checkPassValid();
    bool checkVarifyValid();

    Ui::ResetDialog *ui;
    // 请求 id -> 处理函数，收到回包后按 id 分派
    QMap<ReqId, std::function<void(const QJsonObject &)>> _handlers;
    // 错误类型 -> 提示文本（每次只显示一条）
    QMap<TipErr, QString> _tip_errs;
};

#endif // RESETDIALOG_H
