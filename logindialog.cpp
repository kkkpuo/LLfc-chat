#include "logindialog.h"
#include "ui_logindialog.h"
#include <QDebug>

LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::LoginDialog)
{
    ui->setupUi(this);

    // day13 · 「忘记密码」复用 ClickedLabel：normal/hover + selected/selected_hover 两组状态
    ui->label_forget->SetState("normal", "hover", "", "selected", "selected_hover", "");
    ui->label_forget->setCursor(Qt::PointingHandCursor);
    connect(ui->label_forget, &ClickedLabel::clicked, this, &LoginDialog::slot_forget_pwd);
}

LoginDialog::~LoginDialog()
{
    delete ui;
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
