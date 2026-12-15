// ============================================================================
// day04 · HttpConnection.cpp
// ============================================================================
#include "HttpConnection.h"
#include "LogicSystem.h"

#include <boost/core/ignore_unused.hpp>

// ---------------------------------------------------------------------------
// URL 编解码小工具（本节只用 UrlDecode，UrlEncode 留到后面 POST / 客户端联调用）
// 放在匿名命名空间 = 只在本 .cpp 内可见，不会和其它文件的同名函数冲突。
// ---------------------------------------------------------------------------
namespace {

// 一个 0~15 的值转成 16 进制字符：0~9 -> '0'~'9'，10~15 -> 'A'~'F'
unsigned char ToHex(unsigned char x)
{
    return x > 9 ? x + 55 : x + 48;
}

// 16 进制字符转回 0~15
unsigned char FromHex(unsigned char x)
{
    if (x >= 'A' && x <= 'Z') return x - 'A' + 10;
    if (x >= 'a' && x <= 'z') return x - 'a' + 10;
    if (x >= '0' && x <= '9') return x - '0';
    // 教程原文是 assert(0) 然后 return y（y 未初始化）：
    // Debug 下直接 abort，Release 下 assert 被去掉会返回随机值。这里改成安全返回 0。
    return 0;
}

[[maybe_unused]] std::string UrlEncode(const std::string& str)
{
    std::string strTemp;
    for (unsigned char ch : str) {
        if (std::isalnum(ch) || ch == '-' || ch == '_' || ch == '.' || ch == '~') {
            strTemp += static_cast<char>(ch);       // 安全字符，原样保留
        }
        else if (ch == ' ') {
            strTemp += '+';                        // 空格在 form 编码里是 '+'
        }
        else {
            strTemp += '%';                        // 其它字节 -> %HH
            strTemp += static_cast<char>(ToHex(ch >> 4));       // 高 4 位
            strTemp += static_cast<char>(ToHex(ch & 0x0F));     // 低 4 位
        }
    }
    return strTemp;
}

std::string UrlDecode(const std::string& str)
{
    std::string strTemp;
    for (std::size_t i = 0; i < str.length(); ++i) {
        if (str[i] == '+') {
            strTemp += ' ';
        }
        else if (str[i] == '%') {
            // 教程原文是 assert(i + 2 < length)：遇到 "abc%" 这种残缺输入，
            // Debug 会 abort、Release 会越界读。这里降级为"原样保留"更稳。
            if (i + 2 >= str.length()) {
                strTemp += '%';
                continue;
            }
            unsigned char high = FromHex(static_cast<unsigned char>(str[++i]));
            unsigned char low  = FromHex(static_cast<unsigned char>(str[++i]));
            strTemp += static_cast<char>(high * 16 + low);
        }
        else {
            strTemp += str[i];
        }
    }
    return strTemp;
}

} // namespace

HttpConnection::HttpConnection(net::io_context& io_context)
    : _socket(io_context)
{
}

// ---------------------------------------------------------------------------
// Start：挂一个异步读，读到完整 HTTP 请求后回调
//
// http::async_read(stream, buffer, message, handler) 四个参数：
//   stream  = _socket   异步流
//   buffer  = _buffer   动态缓冲，装原始字节
//   message = _request  beast 一边读一边把报文解析进这个对象
//   handler = lambda    成功/失败都会被调用；bytes_transferred 是本次读到的字节数
// ---------------------------------------------------------------------------
void HttpConnection::Start()
{
    auto self = shared_from_this();     // 同样的"续命"手法

    http::async_read(_socket, _buffer, _request,
        [self](beast::error_code ec, std::size_t bytes_transferred) {
            try {
                if (ec) {
                    std::cout << "http read err is " << ec.message() << std::endl;
                    return;              // 读失败（对端断开/超时），对象随 self 释放
                }

                boost::ignore_unused(bytes_transferred);
                self->HandleReq();      // 分发请求 -> 组装 _response -> async_write
                self->CheckDeadline();  // 回包还没发完，挂上 60 秒超时保护
            }
            catch (const std::exception& exp) {
                std::cout << "exception is " << exp.what() << std::endl;
            }
        });
}

// ---------------------------------------------------------------------------
// HandleReq：day04 只有 GET，day05 补上 POST
// ---------------------------------------------------------------------------
void HttpConnection::HandleReq()
{
    _response.version(_request.version());   // 应答版本跟随请求（HTTP/1.1）
    _response.keep_alive(false);             // 短连接：回完就断开

    if (_request.method() == http::verb::get) {
        PreParseGetParam();                  // 先把 ? 后面的参数拆出来

        bool success = LogicSystem::GetInstance()->HandleGet(_get_url, shared_from_this());

        if (!success) {
            _response.result(http::status::not_found);
            _response.set(http::field::content_type, "text/plain");
            beast::ostream(_response.body()) << "url not found\r\n";
            WriteResponse();
            return;
        }

        _response.result(http::status::ok);
        _response.set(http::field::server, "GateServer");
        WriteResponse();
        return;
    }

    // day05 · POST：把 target 显式转成 std::string 再查路由表
    //（_request.target() 是 beast::string_view，不能隐式转 std::string）
    if (_request.method() == http::verb::post) {
        const auto target = _request.target();
        const std::string path(target.data(), target.size());

        bool success = LogicSystem::GetInstance()->HandlePost(path, shared_from_this());
        if (!success) {
            _response.result(http::status::not_found);
            _response.set(http::field::content_type, "text/plain");
            beast::ostream(_response.body()) << "url not found\r\n";
            WriteResponse();
            return;
        }

        _response.result(http::status::ok);
        _response.set(http::field::server, "GateServer");
        WriteResponse();
        return;
    }

    // 【教学补充，教程原文没有】其它 method 如果不回包，客户端会一直挂到 60 秒超时，
    // 初学者会以为"服务器卡死了"。这里直接回 400，行为可预期。
    _response.result(http::status::bad_request);
    _response.set(http::field::content_type, "text/plain");
    beast::ostream(_response.body()) << "only GET/POST is supported\r\n";
    WriteResponse();
}

// ---------------------------------------------------------------------------
// WriteResponse：异步写回包，写完 shutdown 写端并取消定时器
// ---------------------------------------------------------------------------
void HttpConnection::WriteResponse()
{
    auto self = shared_from_this();

    // dynamic_body 必须先告诉对方 body 有多少字节，否则浏览器不知道何时读完。
    _response.content_length(_response.body().size());

    http::async_write(_socket, _response,
        [self](beast::error_code ec, std::size_t)
        {
            self->_socket.shutdown(tcp::socket::shutdown_send, ec);
            self->deadline_.cancel();   // cancel 会让定时器回调拿到 operation_aborted
        });
}

// ---------------------------------------------------------------------------
// CheckDeadline：定时器到点还没被 cancel，就强行 close socket
// ---------------------------------------------------------------------------
void HttpConnection::CheckDeadline()
{
    auto self = shared_from_this();

    deadline_.async_wait([self](beast::error_code ec)
        {
            if (!ec) {
                // 超时：关掉 socket，挂在这上面的异步操作会立刻以错误码返回
                self->_socket.close(ec);
            }
        });
}

// ---------------------------------------------------------------------------
// PreParseGetParam：/get_test?key1=value1&key2=value2
//   -> _get_url = "/get_test"
//   -> _get_params = { {"key1","value1"}, {"key2","value2"} }
//
// 【对照教程原文】
//  1) _request.target() 返回的是 beast::string_view，不是 std::string，
//     直接 `_get_url = uri.substr(...)` 会编译失败，这里显式构造 std::string；
//  2) 教程用 find('&') + erase(0, pos+1) 反复裁剪字符串，这里改成游标 start，
//     逻辑等价，但少了 O(n^2) 的拷贝，也能正确处理结尾多一个 '&' 的情况；
//  3) 每个 key/value 都过 UrlDecode，所以 %E4%B8%AD / '+' 这类编码能还原。
// ---------------------------------------------------------------------------
void HttpConnection::PreParseGetParam()
{
    auto target = _request.target();
    const std::string uri(target.data(), target.size());

    auto query_pos = uri.find('?');
    if (query_pos == std::string::npos) {
        _get_url = uri;
        return;
    }

    _get_url = uri.substr(0, query_pos);
    const std::string query_string = uri.substr(query_pos + 1);

    std::size_t start = 0;
    while (start < query_string.size()) {
        std::size_t amp = query_string.find('&', start);
        std::size_t end = (amp == std::string::npos) ? query_string.size() : amp;
        std::string pair = query_string.substr(start, end - start);

        std::size_t eq_pos = pair.find('=');
        if (eq_pos != std::string::npos) {
            std::string key   = UrlDecode(pair.substr(0, eq_pos));
            std::string value = UrlDecode(pair.substr(eq_pos + 1));
            _get_params[key] = value;
        }

        if (amp == std::string::npos) break;
        start = amp + 1;
    }
}
