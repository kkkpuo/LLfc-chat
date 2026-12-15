#pragma once
// ============================================================================
// day04 · HttpConnection.h —— "一条连接一个对象"
//
// 成员就是 http::async_read 需要的三件套 + 应答 + 定时器：
//   _socket   : 异步可读流（AsyncReadStream）
//   _buffer   : 动态缓冲区（HTTP body 可能是文本/图片/音频，大小不固定）
//   _request  : 请求报文解析器（beast 会把字节流填进这个对象）
//   _response : 应答报文
//   deadline_ : 60 秒超时保护
// ============================================================================
#include "const.h"

class LogicSystem;

class HttpConnection : public std::enable_shared_from_this<HttpConnection>
{
    // LogicSystem 里注册的路由回调需要直接往 _response / _get_params 里读写。
    friend class LogicSystem;

public:
    // day08：不再接收现成 socket，而是从 AsioIOServicePool 拿到一个 io_context 自建 socket，
    // 由 CServer 通过 GetSocket() 把它交给 async_accept 填连接。
    explicit HttpConnection(net::io_context& io_context);
    void Start();

    tcp::socket& GetSocket() { return _socket; }

    // 路由回调（LogicSystem 里注册的 lambda）通过这几个访问器写应答、读参数、读请求体。
    // 教程原文是 `friend class LogicSystem` 后直接摸私有成员；GCC 没问题，
    // 但个别 MSVC 版本对「友元成员函数里的 lambda 访问私有成员」会报 C2248，
    // 用公开访问器最稳，也更符合封装原则。friend 声明仍保留，方便对照教程。
    http::response<http::dynamic_body>& Response() { return _response; }
    http::request<http::dynamic_body>& Request() { return _request; }  // day05：读 POST body
    const std::unordered_map<std::string, std::string>& GetParams() const { return _get_params; }

private:
    void CheckDeadline();        // 启动/检查 60 秒超时定时器
    void WriteResponse();        // 异步回包 + 关闭写端
    void HandleReq();            // 请求分发：GET / POST -> LogicSystem
    void PreParseGetParam();     // 把 /get_test?k=v&k2=v2 拆成 url + 参数表

    tcp::socket _socket;

    // The buffer for performing reads.
    beast::flat_buffer _buffer{ 8192 };

    // The request message.
    http::request<http::dynamic_body> _request;

    // The response message.
    http::response<http::dynamic_body> _response;

    // The timer for putting a deadline on connection processing.
    // 【注意】_socket 必须声明在 deadline_ 之前：C++ 按声明顺序初始化成员，
    // deadline_ 的初始化表达式里用到了 _socket.get_executor()。
    net::steady_timer deadline_{
        _socket.get_executor(), std::chrono::seconds(60) };

    // GET 参数解析结果：/get_test?key1=value1 -> _get_url="/get_test"
    std::string _get_url;
    std::unordered_map<std::string, std::string> _get_params;
};
