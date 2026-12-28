#include "logindialog.h"
#include "ui_logindialog.h"
#include "global.h"
#include "httpmgr.h"
#include "tcpMgr.h"
#include <QDebug>
#include <QJsonDocument>
#include <QUrl>
#include <QLineEdit>

LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::LoginDialog)
{
    ui->setupUi(this);

    initUI();

    // day14 · 接收登录模块的 http 回包
    connect(HttpMgr::GetInstance().get(), &HttpMgr::sig_login_mod_finish,
            this, &LoginDialog::slot_login_mod_finish);

    // day15 · 登录成功 → 请求 TcpMgr 连接聊天服务器；再监听连接结果
    connect(this, &LoginDialog::sig_connect_tcp,
            TcpMgr::GetInstance().get(), &TcpMgr::slot_tcp_connect);
    connect(TcpMgr::GetInstance().get(), &TcpMgr::sig_con_success,
            this, &LoginDialog::slot_tcp_con_finish);

    initHttpHandlers();
}

LoginDialog::~LoginDialog()
{
    delete ui;
}

void LoginDialog::initUI()
{
    ui->err_tip->setProperty("state", "normal");
    repolish(ui->err_tip);
    ui->err_tip->clear();

    // day13 · 「忘记密码」复用 ClickedLabel：normal/hover + selected/selected_hover 两组状态
    ui->label_forget->SetState("normal", "hover", "", "selected", "selected_hover", "");
    ui->label_forget->setCursor(Qt::PointingHandCursor);
    connect(ui->label_forget, &ClickedLabel::clicked, this, &LoginDialog::slot_forget_pwd);

    // day14 · 登录密码显隐：直接复用注册界面的 ClickedLabel 四张眼睛图
    ui->pass_visible->setCursor(Qt::PointingHandCursor);
    ui->pass_visible->SetState("unvisible", "unvisible_hover", "", "visible",
                               "visible_hover", "");
    connect(ui->pass_visible, &ClickedLabel::clicked, this, [this]() {
        auto state = ui->pass_visible->GetCurState();
        if (state == ClickLbState::Normal) {
            ui->lE_pwd->setEchoMode(QLineEdit::Password);
        } else {
            ui->lE_pwd->setEchoMode(QLineEdit::Normal);
        }
    });
}

void LoginDialog::on_btn_regist_clicked()
{
    emit switchRegist();
}

void LoginDialog::slot_forget_pwd()
{
    qDebug() << "slot forget pwd";
    emit switchReset();
}

void LoginDialog::on_btn_login_clicked()
{
    qDebug() << "login btn clicked";
    if (!checkUserValid()) {
        return;
    }
    if (!checkPwdValid()) {
        return;
    }

    auto user = ui->lE_User->text();
    auto pwd = ui->lE_pwd->text();

    // day15 · 登录请求发出后先禁按钮，等结果（成功连上 / 失败）再放开
    enableBtn(false);

    // day14 · 密码先经 xorString 异或再发给 GateServer，避免抓包直接看到明文
    QJsonObject json_obj;
    json_obj["user"] = user;
    json_obj["passwd"] = xorString(pwd);
    HttpMgr::GetInstance()->PostHttpReq(QUrl(gate_url_prefix + "/user_login"),
                                        json_obj, ReqId::ID_LOGIN_USER,
                                        Modules::LOGINMOD);
}

bool LoginDialog::checkUserValid()
{
    auto user = ui->lE_User->text();
    if (user.isEmpty()) {
        showTip(tr("用户名不能为空"), false);
        return false;
    }
    return true;
}

bool LoginDialog::checkPwdValid()
{
    auto pwd = ui->lE_pwd->text();
    if (pwd.length() < 6 || pwd.length() > 15) {
        showTip(tr("密码长度应为6~15"), false);
        return false;
    }
    return true;
}

void LoginDialog::showTip(QString str, bool b_ok)
{
    if (b_ok) {
        ui->err_tip->setProperty("state", "normal");
    } else {
        ui->err_tip->setProperty("state", "err");
    }
    ui->err_tip->setText(str);
    repolish(ui->err_tip);
}

void LoginDialog::enableBtn(bool enabled)
{
    ui->btn_login->setEnabled(enabled);
}

void LoginDialog::initHttpHandlers()
{
    // day14 · /user_login 回包处理：成功时带 uid/token/host/port
    _handlers.insert(ReqId::ID_LOGIN_USER, [this](const QJsonObject &jsonObj) {
        int error = jsonObj["error"].toInt();
        if (error != ErrorCodes::SUCCESS) {
            switch (error) {
            case ErrorCodes::PasswdInvalid:
                showTip(tr("用户名或密码错误"), false);
                break;
            case ErrorCodes::RPCFailed:
                showTip(tr("获取聊天服务器失败"), false);
                break;
            default:
                showTip(tr("参数错误"), false);
                break;
            }
            enableBtn(true);
            return;
        }

        auto user = jsonObj["user"].toString();
        // day15 · 不在这里直接连 TCP，而是把服务器信息发给 TcpMgr，
        // 由它统一管理长连接（TcpMgr 是单例，整个客户端只有一个 socket）
        ServerInfo si;
        si.Uid = jsonObj["uid"].toInt();
        si.Host = jsonObj["host"].toString();
        si.Port = jsonObj["port"].toString();
        si.Token = jsonObj["token"].toString();

        _uid = si.Uid;
        _token = si.Token;
        showTip(tr("登录成功"), true);
        qDebug() << "user is " << user << ", uid is " << si.Uid << ", host is "
                 << si.Host << ", port is " << si.Port;
        emit sig_connect_tcp(si);
    });
}

void LoginDialog::slot_login_mod_finish(ReqId id, QString res, ErrorCodes err)
{
    if (err != ErrorCodes::SUCCESS) {
        showTip(tr("网络请求错误"), false);
        enableBtn(true);
        return;
    }

    QJsonDocument jsonDoc = QJsonDocument::fromJson(res.toUtf8());
    if (jsonDoc.isNull() || !jsonDoc.isObject()) {
        showTip(tr("json解析错误"), false);
        enableBtn(true);
        return;
    }

    if (!_handlers.contains(id)) {
        showTip(tr("未知的请求类型"), false);
        enableBtn(true);
        return;
    }
    _handlers[id](jsonDoc.object());
}

// day15 · 聊天服务器 TCP 连接结果
void LoginDialog::slot_tcp_con_finish(bool bsuccess)
{
    if (bsuccess) {
        showTip(tr("聊天服务连接成功，正在登录..."), true);

        // 长连接建立后发第一包：聊天登录请求（uid + token）
        QJsonObject jsonObj;
        jsonObj["uid"] = _uid;
        jsonObj["token"] = _token;
        QJsonDocument doc(jsonObj);
        QString jsonString = doc.toJson(QJsonDocument::Indented);

        emit TcpMgr::GetInstance()->sig_send_data(ReqId::ID_CHAT_LOGIN, jsonString);
    } else {
        showTip(tr("网络异常"), false);
        enableBtn(true);
    }
}
