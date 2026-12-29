#pragma once
// ============================================================================
// day16 · MsgNode.h —— 收发缓冲节点
//
// MsgNode    : 一段固定长度的字节缓冲（_data 末尾多留 1 字节放 '\0'，方便当字符串打印）
// RecvNode   : 接收节点，多带一个消息 ID
// SendNode   : 发送节点，构造时把「2B 大端 ID + 2B 大端长度」直接拼到消息体前面
// ============================================================================
#include "const.h"

class MsgNode
{
public:
    explicit MsgNode(short max_len)
        : _cur_len(0), _total_len(max_len)
    {
        _data = new char[_total_len + 1]();
        _data[_total_len] = '\0';
    }

    virtual ~MsgNode()
    {
        delete[] _data;
    }

    MsgNode(const MsgNode&) = delete;
    MsgNode& operator=(const MsgNode&) = delete;

    void Clear()
    {
        ::memset(_data, 0, static_cast<std::size_t>(_total_len) + 1);
        _cur_len = 0;
    }

    short _cur_len;
    short _total_len;
    char* _data;
};

class RecvNode : public MsgNode
{
public:
    RecvNode(short max_len, short msg_id)
        : MsgNode(max_len), _msg_id(msg_id) {}

    short _msg_id;
};

class SendNode : public MsgNode
{
public:
    SendNode(const char* msg, short max_len, short msg_id)
        : MsgNode(static_cast<short>(max_len + HEAD_TOTAL_LEN)), _msg_id(msg_id)
    {
        // 帧头按大端（网络字节序）写入：先高位再低位，和客户端 QDataStream::BigEndian 一致
        _data[0] = static_cast<char>((msg_id >> 8) & 0xFF);
        _data[1] = static_cast<char>(msg_id & 0xFF);
        _data[2] = static_cast<char>((max_len >> 8) & 0xFF);
        _data[3] = static_cast<char>(max_len & 0xFF);
        if (max_len > 0) {
            ::memcpy(_data + HEAD_TOTAL_LEN, msg, static_cast<std::size_t>(max_len));
        }
    }

    short _msg_id;
};
