#include "resetdialog.h"
#include "ui_resetdialog.h"
#include "global.h"
#include "httpmgr.h"
#include <QDebug>
#include <QJsonDocument>
#include <QUrl>
#include <QRegularExpression>
#include <QLineEdit>

ResetDialog::ResetDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ResetDialog)
{
    ui->setupUi(this);

    initUI();

    // 重置模块 http 响应
    connect(HttpMgr::GetInstance().get(), &HttpMgr::sig_reset_mod_finish,
            this, &ResetDialog::slot_reset_mod_finish);

    initHttpHandlers();
}

ResetDialog::~ResetDialog()
{
    delete ui;
}

void ResetDialog::initUI()
{
    ui->err_tip->setProperty("state", "normal");
    repolish(ui->err_tip);
    ui->err_tip->clear();

    // 输入框编辑完成后校验，错误进缓存表
    connect(ui->user_edit, &QLineEdit::editingFinished, this, [this]() {
        checkUserValid();
    });
    connect(ui->email_edit, &QLineEdit::editingFinished, this, [this]() {
        checkEmailValid();
    });
    connect(ui->pwd_edit, &QLineEdit::editingFinished, this, [this]() {
        checkPassValid();
    });
    connect(ui->varify_edit, &QLineEdit::editingFinished, this, [this]() {
        checkVarifyValid();
    });

    // 密码显隐：复用 ClickedLabel 六状态
    ui->pass_visible->setCursor(Qt::PointingHandCursor);
    ui->pass_visible->SetState("unvisible", "unvisible_hover", "", "visible",
                               "visible_hover", "");
    connect(ui->pass_visible, &ClickedLabel::clicked, this, [this]() {
        auto state = ui->pass_visible->GetCurState();
        if (state == ClickLbState::Normal) {
            ui->pwd_edit->setEchoMode(QLineEdit::Password);
        } else {
            ui->pwd_edit->setEchoMode(QLineEdit::Normal);
        }
    });
}

// 获取验证码：先校验邮箱，再发 /get_varifycode（走 RESETMOD 模块）
void ResetDialog::on_varify_btn_clicked()
{
    qDebug() << "receive varify btn clicked";
    if (!checkEmailValid()) {
        return;
    }
    auto email = ui->email_edit->text();
    QJsonObject json_obj;
    json_obj["email"] = email;
    HttpMgr::GetInstance()->PostHttpReq(QUrl(gate_url_prefix + "/get_varifycode"),
                                        json_obj, ReqId::ID_GET_VARIFY_CODE,
                                        Modules::RESETMOD);
}

// 确定：四项校验全过才发 /reset_pwd
void ResetDialog::on_sure_btn_clicked()
{
    if (!checkUserValid()) {
        return;
    }
    if (!checkEmailValid()) {
        return;
    }
    if (!checkPassValid()) {
        return;
    }
    if (!checkVarifyValid()) {
        return;
    }

    QJsonObject json_obj;
    json_obj["user"] = ui->user_edit->text();
    json_obj["email"] = ui->email_edit->text();
    json_obj["passwd"] = xorString(ui->pwd_edit->text());
    json_obj["varifycode"] = ui->varify_edit->text();
    HttpMgr::GetInstance()->PostHttpReq(QUrl(gate_url_prefix + "/reset_pwd"),
                                        json_obj, ReqId::ID_RESET_PWD,
                                        Modules::RESETMOD);
}

void ResetDialog::on_cancel_btn_clicked()
{
    emit sigSwitchLogin();
}

void ResetDialog::showTip(QString str, bool b_ok)
{
    if (b_ok) {
        ui->err_tip->setProperty("state", "normal");
    } else {
        ui->err_tip->setProperty("state", "err");
    }
    ui->err_tip->setText(str);
    repolish(ui->err_tip);
}

// 错误提示缓存：加一条 / 删一条，每次只显示一条
void ResetDialog::AddTipErr(TipErr te, QString tips)
{
    _tip_errs[te] = tips;
    showTip(tips, false);
}

void ResetDialog::DelTipErr(TipErr te)
{
    _tip_errs.remove(te);
    if (_tip_errs.empty()) {
        ui->err_tip->clear();
        return;
    }
    showTip(_tip_errs.first(), false);
}

bool ResetDialog::checkUserValid()
{
    if (ui->user_edit->text() == "") {
        AddTipErr(TipErr::TIP_USER_ERR, tr("用户名不能为空"));
        return false;
    }
    DelTipErr(TipErr::TIP_USER_ERR);
    return true;
}

bool ResetDialog::checkEmailValid()
{
    auto email = ui->email_edit->text();
    QRegularExpression regex(R"((\w+)(\.|_)?(\w*)@(\w+)(\.(\w+))+)");
    bool match = regex.match(email).hasMatch();
    if (!match) {
        AddTipErr(TipErr::TIP_EMAIL_ERR, tr("邮箱地址不正确"));
        return false;
    }
    DelTipErr(TipErr::TIP_EMAIL_ERR);
    return true;
}

bool ResetDialog::checkPassValid()
{
    auto pass = ui->pwd_edit->text();
    if (pass.length() < 6 || pass.length() > 15) {
        AddTipErr(TipErr::TIP_PWD_ERR, tr("密码长度应为6~15"));
        return false;
    }

    // 只允许字母、数字和特定特殊字符
    QRegularExpression regExp("^[a-zA-Z0-9!@#$%^&*]{6,15}$");
    bool match = regExp.match(pass).hasMatch();
    if (!match) {
        AddTipErr(TipErr::TIP_PWD_ERR, tr("不能包含非法字符"));
        return false;
    }

    DelTipErr(TipErr::TIP_PWD_ERR);
    return true;
}

bool ResetDialog::checkVarifyValid()
{
    if (ui->varify_edit->text().isEmpty()) {
        AddTipErr(TipErr::TIP_VARIFY_ERR, tr("验证码不能为空"));
        return false;
    }
    DelTipErr(TipErr::TIP_VARIFY_ERR);
    return true;
}

void ResetDialog::initHttpHandlers()
{
    // 获取验证码回包
    _handlers.insert(ReqId::ID_GET_VARIFY_CODE, [this](const QJsonObject &jsonObj) {
        int error = jsonObj["error"].toInt();
        if (error != ErrorCodes::SUCCESS) {
            showTip(tr("参数错误"), false);
            return;
        }
        auto email = jsonObj["email"].toString();
        showTip(tr("验证码已发送到邮箱，注意查收"), true);
        qDebug() << "email is " << email;
    });

    // 重置密码回包
    _handlers.insert(ReqId::ID_RESET_PWD, [this](const QJsonObject &jsonObj) {
        int error = jsonObj["error"].toInt();
        if (error != ErrorCodes::SUCCESS) {
            switch (error) {
            case ErrorCodes::VarifyExpired:
                showTip(tr("验证码已过期，请重新获取"), false);
                break;
            case ErrorCodes::VarifyCodeErr:
                showTip(tr("验证码错误"), false);
                break;
            case ErrorCodes::EmailNotMatch:
                showTip(tr("用户名和邮箱不匹配"), false);
                break;
            case ErrorCodes::PasswdUpFailed:
                showTip(tr("更新密码失败"), false);
                break;
            default:
                showTip(tr("参数错误"), false);
                break;
            }
            return;
        }
        auto email = jsonObj["email"].toString();
        showTip(tr("重置成功,点击返回登录"), true);
        qDebug() << "email is " << email;
    });
}

void ResetDialog::slot_reset_mod_finish(ReqId id, QString res, ErrorCodes err)
{
    if (err != ErrorCodes::SUCCESS) {
        showTip(tr("网络请求错误"), false);
        return;
    }

    // 解析 JSON 字符串
    QJsonDocument jsonDoc = QJsonDocument::fromJson(res.toUtf8());
    if (jsonDoc.isNull()) {
        showTip(tr("json解析错误"), false);
        return;
    }
    if (!jsonDoc.isObject()) {
        showTip(tr("json解析错误"), false);
        return;
    }

    if (!_handlers.contains(id)) {
        showTip(tr("未知的请求类型"), false);
        return;
    }
    _handlers[id](jsonDoc.object());
}
