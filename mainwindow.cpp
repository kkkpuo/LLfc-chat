#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , _login_dlg(nullptr)
    , _regist_dlg(nullptr)
{
    ui->setupUi(this);
    setWindowTitle("QQ");

    // day12 · 主窗口只负责承载当前界面：先创建并显示登录界面
    _login_dlg = new LoginDialog(this);
    _login_dlg->setWindowFlags(Qt::CustomizeWindowHint|Qt::FramelessWindowHint);
    setCentralWidget(_login_dlg);

    // 登录界面 -> 注册界面
    connect(_login_dlg, &LoginDialog::switchRegist, this, &MainWindow::SlotSwitchReg);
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

    if (_login_dlg) {
        _login_dlg->hide();
    }
    setCentralWidget(_regist_dlg);
    _regist_dlg->show();
}

// day12 · 从注册界面切回登录界面
void MainWindow::SlotSwitchLogin()
{
    _login_dlg = new LoginDialog(this);
    _login_dlg->setWindowFlags(Qt::CustomizeWindowHint|Qt::FramelessWindowHint);
    connect(_login_dlg, &LoginDialog::switchRegist, this, &MainWindow::SlotSwitchReg);

    if (_regist_dlg) {
        _regist_dlg->hide();
    }
    setCentralWidget(_login_dlg);
    _login_dlg->show();
}
