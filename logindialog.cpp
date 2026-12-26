#include "logindialog.h"
#include "ui_logindialog.h"
#include "global.h"
#include "httpmgr.h"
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
            return;
        }

        auto user = jsonObj["user"].toString();
        auto uid = jsonObj["uid"].toInt();
        auto token = jsonObj["token"].toString();
        auto host = jsonObj["host"].toString();
        auto port = jsonObj["port"].toString();
        showTip(tr("登录成功"), true);
        qDebug() << "login success, user is " << user << ", uid is " << uid
                 << ", host is " << host << ", port is " << port;
        emit sigLoginSuccess(uid, token, host, port);
    });
}

void LoginDialog::slot_login_mod_finish(ReqId id, QString res, ErrorCodes err)
{
    if (err != ErrorCodes::SUCCESS) {
        showTip(tr("网络请求错误"), false);
        return;
    }

    QJsonDocument jsonDoc = QJsonDocument::fromJson(res.toUtf8());
    if (jsonDoc.isNull() || !jsonDoc.isObject()) {
        showTip(tr("json解析错误"), false);
        return;
    }

    if (!_handlers.contains(id)) {
        showTip(tr("未知的请求类型"), false);
        return;
    }
    _handlers[id](jsonDoc.object());
}
