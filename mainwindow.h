#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "logindialog.h"
#include "regist.h"
#include "resetdialog.h"
QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void SlotSwitchReg();
    // day12 · 从注册界面切回登录界面
    void SlotSwitchLogin();
    // day13 · 从登录界面切到重置密码界面
    void SlotSwitchReset();
private:
    Ui::MainWindow *ui;
    LoginDialog *_login_dlg;
    regist *_regist_dlg;
    ResetDialog *_reset_dlg;
};
#endif // MAINWINDOW_H
