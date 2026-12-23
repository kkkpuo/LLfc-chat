#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , _login_dlg(nullptr)
    , _regist_dlg(nullptr)
    , _reset_dlg(nullptr)
{
    ui->setupUi(this);
    setWindowTitle("QQ");

    // day12 · 主窗口只负责承载当前界面：先创建并显示登录界面
    _login_dlg = new LoginDialog(this);
    _login_dlg->setWindowFlags(Qt::CustomizeWindowHint|Qt::FramelessWindowHint);
    setCentralWidget(_login_dlg);

    // 登录界面 -> 注册界面
    connect(_login_dlg, &LoginDialog::switchRegist, this, &MainWindow::SlotSwitchReg);
    // day13 · 登录界面 -> 重置密码界面（忘记密码）
    connect(_login_dlg, &LoginDialog::switchReset, this, &MainWindow::SlotSwitchReset);
}

MainWindow::~MainWindow()
{
    delete ui;
}

// day12 · 每次切到注册界面都新建一个干净的 regist（状态/倒计时不会残留）
void MainWindow::SlotSwitchReg()
{
    _regist_dlg = new regist(this);
    _regist_dlg->setWindowFlags(Qt::CustomizeWindowHint|Qt::FramelessWindowHint);
    connect(_regist_dlg, &regist::sigSwitchLogin, this, &MainWindow::SlotSwitchLogin);

    setCentralWidget(_regist_dlg);   // 旧界面由 setCentralWidget 自动销毁
    _login_dlg = nullptr;
    _reset_dlg = nullptr;
    _regist_dlg->show();
}

// day12 · 从注册/重置界面切回登录界面（day13 起重置也走这里）
void MainWindow::SlotSwitchLogin()
{
    _login_dlg = new LoginDialog(this);
    _login_dlg->setWindowFlags(Qt::CustomizeWindowHint|Qt::FramelessWindowHint);
    connect(_login_dlg, &LoginDialog::switchRegist, this, &MainWindow::SlotSwitchReg);
    connect(_login_dlg, &LoginDialog::switchReset, this, &MainWindow::SlotSwitchReset);

    setCentralWidget(_login_dlg);
    _regist_dlg = nullptr;
    _reset_dlg = nullptr;
    _login_dlg->show();
}

// day13 · 从登录界面切到重置密码界面
void MainWindow::SlotSwitchReset()
{
    _reset_dlg = new ResetDialog(this);
    _reset_dlg->setWindowFlags(Qt::CustomizeWindowHint|Qt::FramelessWindowHint);
    connect(_reset_dlg, &ResetDialog::sigSwitchLogin, this, &MainWindow::SlotSwitchLogin);

    setCentralWidget(_reset_dlg);
    _login_dlg = nullptr;
    _regist_dlg = nullptr;
    _reset_dlg->show();
}
