#ifndef TCPMGR_H
#define TCPMGR_H
#include <QTcpSocket>
#include "singleton.h"
#include "global.h"

// day15 · 客户端 TCP 长连接管理器（全局单例）：
// 负责连接 ChatServer、按「2 字节消息ID + 2 字节长度 + 消息体」的帧格式收发，
// 并处理 TCP 粘包/拆包（半包先存缓冲区，到齐一包才交给业务层）。
class TcpMgr : public QObject, public Singleton<TcpMgr>,
        public std::enable_shared_from_this<TcpMgr>
{
    Q_OBJECT
public:
    TcpMgr();
private slots:
    // socket 可读时调用：读入缓冲区并循环拆包
    void slot_ready_read();
public slots:
    void slot_tcp_connect(ServerInfo si);
    void slot_send_data(ReqId reqId, QString data);
signals:
    void sig_con_success(bool bsuccess);
    void sig_send_data(ReqId reqId, QString data);
private:
    QTcpSocket _socket;
    QString _host;
    quint16 _port;
    QByteArray _buffer;       // 接收缓冲区：未凑成完整包的数据留在这里
    bool _b_recv_pending;     // 头已解析、消息体还没收齐
    quint16 _message_id;
    quint16 _message_len;
};

#endif // TCPMGR_H
