#include "mainwindow.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QSettings>
#include <QFile>
#include <QDebug>
#include "global.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // day05 · 读取网关配置（config.ini 由 .pro 的 QMAKE_POST_LINK 拷到 exe 所在目录）
    QString app_path = QCoreApplication::applicationDirPath();
    QString fileName = "config.ini";
    QString config_path = QDir::toNativeSeparators(app_path + QDir::separator() + fileName);

    QSettings settings(config_path, QSettings::IniFormat);
    // 带缺省值：万一 config.ini 没拷过去，也不至于拼出 "http://:" 这种无效地址
    QString gate_host = settings.value("GateServer/host", "localhost").toString();
    QString gate_port = settings.value("GateServer/port", "8080").toString();
    gate_url_prefix = "http://" + gate_host + ":" + gate_port;
    qDebug() << "load config from" << config_path << "->" << gate_url_prefix;

    QFile qss(":/style/stylesheet.qss");//读取QSS文件中的内容
    if(qss.open(QFile::ReadOnly))
    {
        qDebug("open success");
        QString style = QLatin1String(qss.readAll());//把字节流转成字符串
        a.setStyleSheet(style);
        qss.close();
    }
    else{
        qDebug("Open failed");
    }

    MainWindow w;
    w.show();
    return a.exec();
}
