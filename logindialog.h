#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>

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
public:
    explicit LoginDialog(QWidget *parent = nullptr);
    ~LoginDialog();

private slots:
    void on_btn_regist_clicked();
    void slot_forget_pwd();

private:
    Ui::LoginDialog *ui;
};

#endif // LOGINDIALOG_H
