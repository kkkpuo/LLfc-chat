#include "tcpMgr.h"
#include <QDataStream>
#include <QDebug>

namespace {
// 协议头：2 字节消息 ID + 2 字节消息体长度（均为网络字节序/大端）
constexpr int HEAD_LEN = static_cast<int>(sizeof(quint16) * 2);
}

TcpMgr::TcpMgr()
    : _host(""), _port(0), _b_recv_pending(false), _message_id(0), _message_len(0)
{
    // 连接建立成功
    connect(&_socket, &QTcpSocket::connected, this, [this]() {
        qDebug() << "Connected to server!";
        emit sig_con_success(true);
    });

    // 收到数据：追加到缓冲区并尝试拆包
    connect(&_socket, &QTcpSocket::readyRead, this, &TcpMgr::slot_ready_read);

    // 连接出错（Qt 6 只有 errorOccurred，旧版 QTcpSocket::error 信号已移除）
    connect(&_socket, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError socketError) {
        qDebug() << "Error:" << _socket.errorString();
        switch (socketError) {
        case QAbstractSocket::ConnectionRefusedError:
            qDebug() << "Connection Refused!";
            emit sig_con_success(false);
            break;
        case QAbstractSocket::RemoteHostClosedError:
            qDebug() << "Remote Host Closed Connection!";
            break;
        case QAbstractSocket::HostNotFoundError:
            qDebug() << "Host Not Found!";
            emit sig_con_success(false);
            break;
        case QAbstractSocket::SocketTimeoutError:
            qDebug() << "Connection Timeout!";
            emit sig_con_success(false);
            break;
        default:
            qDebug() << "Other Error!";
            emit sig_con_success(false);
            break;
        }
    });

    // 连接断开：丢弃残包，避免下次连接把旧数据当新包
    connect(&_socket, &QTcpSocket::disconnected, this, [this]() {
        qDebug() << "Disconnected from server.";
        _buffer.clear();
        _b_recv_pending = false;
    });

    connect(this, &TcpMgr::sig_send_data, this, &TcpMgr::slot_send_data);
}

void TcpMgr::slot_tcp_connect(ServerInfo si)
{
    qDebug() << "receive tcp connect signal";
    _host = si.Host;
    _port = static_cast<quint16>(si.Port.toUShort());

    // 重复连接时先断开旧连接并清空缓冲区
    if (_socket.state() != QAbstractSocket::UnconnectedState) {
        _socket.abort();
    }
    _buffer.clear();
    _b_recv_pending = false;

    qDebug() << "Connecting to server..." << _host << _port;
    _socket.connectToHost(_host, _port);
}

// 线程安全：任何线程想发数据，都发 sig_send_data 信号，靠队列连接切回 socket 所在线程
void TcpMgr::slot_send_data(ReqId reqId, QString data)
{
    quint16 id = static_cast<quint16>(reqId);
    // 消息体统一按 UTF-8 字节发送
    QByteArray dataBytes = data.toUtf8();

    // 长度必须是「字节数」而不是 QString 字符数：中文 1 字符占 3 字节，用 data.size() 会少算
    quint16 len = static_cast<quint16>(dataBytes.size());

    QByteArray block;
    block.reserve(HEAD_LEN + dataBytes.size());
    QDataStream out(&block, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_5_0);
    out.setByteOrder(QDataStream::BigEndian); // 网络字节序

    out << id << len;
    block.append(dataBytes);

    _socket.write(block);
}

// 粘包/拆包核心：收到任意长度字节流 → 反复「读头 → 等够包体 → 取一包」
void TcpMgr::slot_ready_read()
{
    _buffer.append(_socket.readAll());

    forever {
        // 1) 还没读头：缓冲区不足 4 字节就等下次数据；够了就解析头并移除这 4 字节
        if (!_b_recv_pending) {
            if (_buffer.size() < HEAD_LEN) {
                return;
            }
            // 每次拆头都用新的 QDataStream 从缓冲区偏移 0 读，
            // 不能把 stream 建在循环外（它内部记录读位置，移除头部后会错位）
            QDataStream stream(_buffer);
            stream.setVersion(QDataStream::Qt_5_0);
            stream.setByteOrder(QDataStream::BigEndian);
            stream >> _message_id >> _message_len;

            _buffer.remove(0, HEAD_LEN);

            qDebug() << "Message ID:" << _message_id << ", Length:" << _message_len;
        }

        // 2) 包体还没到齐（拆包）：标记半包并退出，剩余数据留在缓冲区等下次 readyRead
        if (_buffer.size() < static_cast<int>(_message_len)) {
            _b_recv_pending = true;
            return;
        }

        // 3) 一包到齐：取出消息体，继续循环处理粘在后面的包
        _b_recv_pending = false;
        QByteArray messageBody = _buffer.left(_message_len);
        _buffer.remove(0, _message_len);
        qDebug() << "receive body msg is " << messageBody;
    }
}
