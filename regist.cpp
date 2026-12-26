#include "regist.h"
#include "ui_regist.h"
#include "global.h"
#include "httpmgr.h"
#include <QDebug>
#include <QJsonDocument>
#include <QUrl>
#include <QTimer>
#include <QRegularExpression>
#include <QLineEdit>

regist::regist(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::regist)
    , _countdown_timer(nullptr)
    , _countdown(5)
{
    ui->setupUi(this);

    initUI();

    // 连接 http 管理类的注册模块信号，注意 GetInstance 返回的是 shared_ptr
    connect(HttpMgr::GetInstance().get(), &HttpMgr::sig_reg_mod_finish,
            this, &regist::slot_reg_mod_finish);

    // 初始化请求 id 对应的处理函数
    initHttpHandlers();
}

regist::~regist()
{
    delete ui;
}

void regist::initUI()
{
    ui->error_tip->setProperty("state", "normal");
    repolish(ui->error_tip);
    ui->error_tip->clear();
    ui->stackedWidget->setCurrentWidget(ui->page);

    // ---------- day12 · 输入框失焦（编辑完成）后校验，错误进缓存表 ----------
    connect(ui->lineEdit_User, &QLineEdit::editingFinished, this, [this]() {
        checkUserValid();
    });
    connect(ui->lineEdit_Email, &QLineEdit::editingFinished, this, [this]() {
        checkEmailValid();
    });
    connect(ui->lineEdit_Pwd, &QLineEdit::editingFinished, this, [this]() {
        checkPassValid();
    });
    connect(ui->lineEdit_RePwd, &QLineEdit::editingFinished, this, [this]() {
        checkConfirmValid();
    });
    connect(ui->lineEdit_Verification, &QLineEdit::editingFinished, this, [this]() {
        checkVarifyValid();
    });

    // ---------- day12 · 密码显隐：ClickedLabel 六种状态 ----------
    ui->pass_visible->setCursor(Qt::PointingHandCursor);
    ui->confirm_visible->setCursor(Qt::PointingHandCursor);

    ui->pass_visible->SetState("unvisible", "unvisible_hover", "", "visible",
                               "visible_hover", "");
    ui->confirm_visible->SetState("unvisible", "unvisible_hover", "", "visible",
                                  "visible_hover", "");

    connect(ui->pass_visible, &ClickedLabel::clicked, this, [this]() {
        auto state = ui->pass_visible->GetCurState();
        if (state == ClickLbState::Normal) {
            ui->lineEdit_Pwd->setEchoMode(QLineEdit::Password);
        } else {
            ui->lineEdit_Pwd->setEchoMode(QLineEdit::Normal);
        }
    });
    connect(ui->confirm_visible, &ClickedLabel::clicked, this, [this]() {
        auto state = ui->confirm_visible->GetCurState();
        if (state == ClickLbState::Normal) {
            ui->lineEdit_RePwd->setEchoMode(QLineEdit::Password);
        } else {
            ui->lineEdit_RePwd->setEchoMode(QLineEdit::Normal);
        }
    });

    // ---------- day12 · 注册成功页的倒计时 ----------
    _countdown_timer = new QTimer(this);
    connect(_countdown_timer, &QTimer::timeout, this, [this]() {
        if (_countdown <= 1) {
            _countdown_timer->stop();
            _countdown = 0;
            emit sigSwitchLogin();
            return;
        }
        --_countdown;
        updateCountdownTip();
    });
}

// day12 · 获取验证码按钮：先校验邮箱，再发 /get_varifycode
void regist::on_pushButton_Gain_clicked()
{
    if (!checkEmailValid()) {
        return;
    }
    auto email = ui->lineEdit_Email->text();
    // day05 · 发送 http post 请求获取验证码，地址从 config.ini 读出的 gate_url_prefix 拼接
    QJsonObject json_obj;
    json_obj["email"] = email;
    HttpMgr::GetInstance()->PostHttpReq(QUrl(gate_url_prefix + "/get_varifycode"),
                                        json_obj, ReqId::ID_GET_VARIFY_CODE,
                                        Modules::REGISTERMOD);
}

// day11 · 注册「确定」按钮：day12 起改为依次校验所有输入框，全部通过才发 /user_register
void regist::on_pushButton_Verify_clicked()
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
    if (!checkConfirmValid()) {
        return;
    }
    if (!checkVarifyValid()) {
        return;
    }

    // day11 发送 http 请求注册用户（字段名与服务端 /user_register 约定一致）
    QJsonObject json_obj;
    json_obj["user"] = ui->lineEdit_User->text();
    json_obj["email"] = ui->lineEdit_Email->text();
    json_obj["passwd"] = xorString(ui->lineEdit_Pwd->text());
    json_obj["confirm"] = xorString(ui->lineEdit_RePwd->text());
    json_obj["varifycode"] = ui->lineEdit_Verification->text();
    HttpMgr::GetInstance()->PostHttpReq(QUrl(gate_url_prefix + "/user_register"),
                                        json_obj, ReqId::ID_REG_USER,
                                        Modules::REGISTERMOD);
}

// day12 · 取消 / 成功页返回按钮：停掉倒计时并切回登录
void regist::on_pushButton_Cancel_clicked()
{
    _countdown_timer->stop();
    emit sigSwitchLogin();
}

void regist::on_return_btn_clicked()
{
    _countdown_timer->stop();
    emit sigSwitchLogin();
}

void regist::showTip(QString str, bool cof)
{
    if(cof)
    {
        ui->error_tip->setProperty("state","normal");
    }
    else
    {
        ui->error_tip->setProperty("state","err");
    }
    ui->error_tip->setText(str);
    repolish(ui->error_tip);
}

// ---------- day12 · 错误提示缓存：加一条 / 删一条，每次只显示一条 ----------
void regist::AddTipErr(TipErr te, QString tips)
{
    _tip_errs[te] = tips;
    showTip(tips, false);
}

void regist::DelTipErr(TipErr te)
{
    _tip_errs.remove(te);
    if (_tip_errs.empty()) {
        ui->error_tip->clear();
        return;
    }
    showTip(_tip_errs.first(), false);
}

bool regist::checkUserValid()
{
    if (ui->lineEdit_User->text() == "") {
        AddTipErr(TipErr::TIP_USER_ERR, tr("用户名不能为空"));
        return false;
    }
    DelTipErr(TipErr::TIP_USER_ERR);
    return true;
}

bool regist::checkEmailValid()
{
    // 验证邮箱的地址正则表达式
    auto email = ui->lineEdit_Email->text();
    QRegularExpression regex(R"((\w+)(\.|_)?(\w*)@(\w+)(\.(\w+))+)");
    bool match = regex.match(email).hasMatch();
    if (!match) {
        AddTipErr(TipErr::TIP_EMAIL_ERR, tr("邮箱地址不正确"));
        return false;
    }
    DelTipErr(TipErr::TIP_EMAIL_ERR);
    return true;
}

bool regist::checkPassValid()
{
    auto pass = ui->lineEdit_Pwd->text();
    if (pass.length() < 6 || pass.length() > 15) {
        AddTipErr(TipErr::TIP_PWD_ERR, tr("密码长度应为6~15"));
        return false;
    }

    // 只允许字母、数字和特定特殊字符，长度 6~15
    QRegularExpression regExp("^[a-zA-Z0-9!@#$%^&*]{6,15}$");
    bool match = regExp.match(pass).hasMatch();
    if (!match) {
        AddTipErr(TipErr::TIP_PWD_ERR, tr("不能包含非法字符"));
        return false;
    }

    DelTipErr(TipErr::TIP_PWD_ERR);
    return true;
}

bool regist::checkConfirmValid()
{
    auto pwd = ui->lineEdit_Pwd->text();
    auto confirm = ui->lineEdit_RePwd->text();
    if (confirm.isEmpty()) {
        AddTipErr(TipErr::TIP_CONFIRM_ERR, tr("确认密码不能为空"));
        return false;
    }
    if (confirm != pwd) {
        AddTipErr(TipErr::TIP_PWD_CONFIRM, tr("密码和确认密码不匹配"));
        return false;
    }
    DelTipErr(TipErr::TIP_CONFIRM_ERR);
    DelTipErr(TipErr::TIP_PWD_CONFIRM);
    return true;
}

bool regist::checkVarifyValid()
{
    auto code = ui->lineEdit_Verification->text();
    if (code.isEmpty()) {
        AddTipErr(TipErr::TIP_VARIFY_ERR, tr("验证码不能为空"));
        return false;
    }
    DelTipErr(TipErr::TIP_VARIFY_ERR);
    return true;
}

// ---------- day12 · 注册成功页切换与倒计时 ----------
void regist::updateCountdownTip()
{
    auto str = QString("注册成功，%1 s后返回登录").arg(_countdown);
    ui->tip_lb->setText(str);
}

void regist::ChangeTipPage()
{
    _countdown_timer->stop();
    _countdown = 5;
    updateCountdownTip();
    ui->stackedWidget->setCurrentWidget(ui->page_2);
    _countdown_timer->start(1000);
}

void regist::initHttpHandlers()
{
    // 注册获取验证码回包的处理逻辑
    _handlers.insert(ReqId::ID_GET_VARIFY_CODE, [this](const QJsonObject &jsonObj){
        int error = jsonObj["error"].toInt();
        if(error != ErrorCodes::SUCCESS){
            showTip(tr("参数错误"),false);
            return;
        }
        auto email = jsonObj["email"].toString();
        showTip(tr("验证码已发送到邮箱，注意查收"), true);
        qDebug()<< "email is " << email ;
    });

    // day11 · 注册用户回包的处理逻辑；day12 起成功后切到成功提示页
    _handlers.insert(ReqId::ID_REG_USER, [this](const QJsonObject &jsonObj){
        int error = jsonObj["error"].toInt();
        if(error != ErrorCodes::SUCCESS){
            // 按服务端错误码给出可读提示（教程只统一提示"参数错误"）
            switch (error) {
            case ErrorCodes::VarifyExpired:
                showTip(tr("验证码已过期，请重新获取"), false);
                break;
            case ErrorCodes::VarifyCodeErr:
                showTip(tr("验证码错误"), false);
                break;
            case ErrorCodes::UserExist:
                showTip(tr("用户名或邮箱已存在"), false);
                break;
            case ErrorCodes::PasswdErr:
                showTip(tr("密码和确认密码不匹配"), false);
                break;
            default:
                showTip(tr("参数错误"), false);
                break;
            }
            return;
        }
        auto email = jsonObj["email"].toString();
        showTip(tr("用户注册成功"), true);
        qDebug() << "email is " << email << ", uid is " << jsonObj["uid"].toInt();
        ChangeTipPage();
    });
}

void regist::slot_reg_mod_finish(ReqId id, QString res, ErrorCodes err)
{
    if(err != ErrorCodes::SUCCESS){
        showTip(tr("网络请求错误"),false);
        return;
    }

    // 解析 JSON 字符串,res需转化为QByteArray
    QJsonDocument jsonDoc = QJsonDocument::fromJson(res.toUtf8());
    // json解析错误
    if(jsonDoc.isNull()){
        showTip(tr("json解析错误"),false);
        return;
    }

    // json解析错误
    if(!jsonDoc.isObject()){
        showTip(tr("json解析错误"),false);
        return;
    }

    QJsonObject jsonObj = jsonDoc.object();

    // 根据 id 调用对应的逻辑，先判断是否注册过处理函数
    if(!_handlers.contains(id)){
        showTip(tr("未知的请求类型"),false);
        return;
    }
    _handlers[id](jsonObj);

    return;
}
