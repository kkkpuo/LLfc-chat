#include "regist.h"
#include "ui_regist.h"
#include "global.h"
#include "httpmgr.h"
#include <QDebug>
#include <QJsonDocument>
#include <QUrl>

regist::regist(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::regist)
{
    ui->setupUi(this);

    ui->error_tip->setProperty("state","normal");
    repolish(ui->error_tip);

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

void regist::on_pushButton_Gain_clicked()
{
    auto email = ui->lineEdit_Email->text();
    // 邮箱地址的正则表达式
    QRegularExpression regex(R"((\w+)(\.|_)?(\w*)@(\w+)(\.(\w+))+)");
    bool match = regex.match(email).hasMatch(); // 执行正则表达式匹配
    if(match){
        // day05 · 发送 http post 请求获取验证码，地址从 config.ini 读出的 gate_url_prefix 拼接
        QJsonObject json_obj;
        json_obj["email"] = email;
        HttpMgr::GetInstance()->PostHttpReq(QUrl(gate_url_prefix + "/get_varifycode"),
                                            json_obj, ReqId::ID_GET_VARIFY_CODE,
                                            Modules::REGISTERMOD);
    }else{
        //提示邮箱不正确
        showTip(tr("邮箱地址不正确"),false);
    }
}

// day11 · 注册「确定」按钮：先在客户端做一轮非空/一致性校验，通过后发 /user_register
void regist::on_pushButton_Verify_clicked()
{
    if (ui->lineEdit_User->text() == "") {
        showTip(tr("用户名不能为空"), false);
        return;
    }
    if (ui->lineEdit_Email->text() == "") {
        showTip(tr("邮箱不能为空"), false);
        return;
    }
    if (ui->lineEdit_Pwd->text() == "") {
        showTip(tr("密码不能为空"), false);
        return;
    }
    if (ui->lineEdit_RePwd->text() == "") {
        showTip(tr("确认密码不能为空"), false);
        return;
    }
    if (ui->lineEdit_RePwd->text() != ui->lineEdit_Pwd->text()) {
        showTip(tr("密码和确认密码不匹配"), false);
        return;
    }
    if (ui->lineEdit_Verification->text() == "") {
        showTip(tr("验证码不能为空"), false);
        return;
    }

    // day11 发送 http 请求注册用户（字段名与服务端 /user_register 约定一致）
    QJsonObject json_obj;
    json_obj["user"] = ui->lineEdit_User->text();
    json_obj["email"] = ui->lineEdit_Email->text();
    json_obj["passwd"] = ui->lineEdit_Pwd->text();
    json_obj["confirm"] = ui->lineEdit_RePwd->text();
    json_obj["varifycode"] = ui->lineEdit_Verification->text();
    HttpMgr::GetInstance()->PostHttpReq(QUrl(gate_url_prefix + "/user_register"),
                                        json_obj, ReqId::ID_REG_USER,
                                        Modules::REGISTERMOD);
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

    // day11 · 注册用户回包的处理逻辑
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
