#include "../server.hpp"
#include <fstream>
#include <sys/stat.h>
#include <regex>
#define DEFAULT_TIMEOUT 5
std::unordered_map<std::string, std::string> _mime_msg = {
    {".aac", "audio/aac"},
    {".abw", "application/x-abiword"},
    {".arc", "application/x-freearc"},
    {".avi", "video/x-msvideo"},
    {".azw", "application/vnd.amazon.ebook"},
    {".bin", "application/octet-stream"},
    {".bmp", "image/bmp"},
    {".bz", "application/x-bzip"},
    {".bz2", "application/x-bzip2"},
    {".csh", "application/x-csh"},
    {".css", "text/css"},
    {".csv", "text/csv"},
    {".doc", "application/msword"},
    {".docx", "application/vnd.openxmlformats￾officedocument.wordprocessingml.document"},
    {".eot", "application/vnd.ms-fontobject"},
    {".epub", "application/epub+zip"},
    {".gif", "image/gif"},
    {".htm", "text/html"},
    {".html", "text/html"},
    {".ico", "image/vnd.microsoft.icon"},
    {".ics", "text/calendar"},
    {".jar", "application/java-archive"},
    {".jpeg", "image/jpeg"},
    {".jpg", "image/jpeg"},
    {".js", "text/javascript"},
    {".json", "application/json"},
    {".jsonld", "application/ld+json"},
    {".mid", "audio/midi"},
    {".midi", "audio/x-midi"},
    {".mjs", "text/javascript"},
    {".mp3", "audio/mpeg"},
    {".mpeg", "video/mpeg"},
    {".mpkg", "application/vnd.apple.installer+xml"},
    {".odp", "application/vnd.oasis.opendocument.presentation"},
    {".ods", "application/vnd.oasis.opendocument.spreadsheet"},
    {".odt", "application/vnd.oasis.opendocument.text"},
    {".oga", "audio/ogg"},
    {".ogv", "video/ogg"},
    {".ogx", "application/ogg"},
    {".otf", "font/otf"},
    {".png", "image/png"},
    {".pdf", "application/pdf"},
    {".ppt", "application/vnd.ms-powerpoint"},
    {".pptx", "application/vnd.openxmlformats-officedocument.presentationml.presentation"},
    {".rar", "application/x-rar-compressed"},
    {".rtf", "application/rtf"},
    {".sh", "application/x-sh"},
    {".svg", "image/svg+xml"},
    {".swf", "application/x-shockwave-flash"},
    {".tar", "application/x-tar"},
    {".tif", "image/tiff"},
    {".tiff", "image/tiff"},
    {".ttf", "font/ttf"},
    {".txt", "text/plain"},
    {".vsd", "application/vnd.visio"},
    {".wav", "audio/wav"},
    {".weba", "audio/webm"},
    {".webm", "video/webm"},
    {".webp", "image/webp"},
    {".woff", "font/woff"},
    {".woff2", "font/woff2"},
    {".xhtml", "application/xhtml+xml"},
    {".xls", "application/vnd.ms-excel"},
    {".xlsx", "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"},
    {".xml", "application/xml"},
    {".xul", "application/vnd.mozilla.xul+xml"},
    {".zip", "application/zip"},
    {".3gp", "video/3gpp"},
    {".3g2", "video/3gpp2"},
    {".7z", "application/x-7z-compressed"}};
std::unordered_map<int, std::string> _statu_msg = {
    {100, "Continue"},
    {101, "Switching Protocol"},
    {102, "Processing"},
    {103, "Early Hints"},
    {200, "OK"},
    {201, "Created"},
    {202, "Accepted"},
    {203, "Non-Authoritative Information"},
    {204, "No Content"},
    {205, "Reset Content"},
    {206, "Partial Content"},
    {207, "Multi-Status"},
    {208, "Already Reported"},
    {226, "IM Used"},
    {300, "Multiple Choice"},
    {301, "Moved Permanently"},
    {302, "Found"},
    {303, "See Other"},
    {304, "Not Modified"},
    {305, "Use Proxy"},
    {306, "unused"},
    {307, "Temporary Redirect"},
    {308, "Permanent Redirect"},
    {400, "Bad Request"},
    {401, "Unauthorized"},
    {402, "Payment Required"},
    {403, "Forbidden"},
    {404, "Not Found"},
    {405, "Method Not Allowed"},
    {406, "Not Acceptable"},
    {407, "Proxy Authentication Required"},
    {408, "Request Timeout"},
    {409, "Conflict"},
    {410, "Gone"},
    {411, "Length Required"},
    {412, "Precondition Failed"},
    {413, "Payload Too Large"},
    {414, "URI Too Long"},
    {415, "Unsupported Media Type"},
    {416, "Range Not Satisfiable"},
    {417, "Expectation Failed"},
    {418, "I'm a teapot"},
    {421, "Misdirected Request"},
    {422, "Unprocessable Entity"},
    {423, "Locked"},
    {424, "Failed Dependency"},
    {425, "Too Early"},
    {426, "Upgrade Required"},
    {428, "Precondition Required"},
    {429, "Too Many Requests"},
    {431, "Request Header Fields Too Large"},
    {451, "Unavailable For Legal Reasons"},
    {501, "Not Implemented"},
    {502, "Bad Gateway"},
    {503, "Service Unavailable"},
    {504, "Gateway Timeout"},
    {505, "HTTP Version Not Supported"},
    {506, "Variant Also Negotiates"},
    {507, "Insufficient Storage"},
    {508, "Loop Detected"},
    {510, "Not Extended"},
    {511, "Network Authentication Required"}};
class Util
{
public:
    // 字符串分割函数 , 将src字符串按照sep字符进行分割，得到的各个子串放到array中，最终返回子串的数量
    static size_t Split(const std::string &src, const std::string &sep, std::vector<std::string> *array)
    {
        int offset = 0;
        while (offset < src.size())
        {
            ssize_t pos = src.find(sep, offset); // 在src字符串偏移量offset处，开始向后查找sep字符/子串，返回查询到的位置
            if (pos == std::string::npos)        // 没找到特定字符
            {
                array->push_back(src.substr(offset));
                return array->size();
            }
            if (pos == offset)
            {
                offset = pos + sep.size();
                continue; // 当前子串为空
            }
            array->push_back(src.substr(offset, pos - offset));
            offset = pos + sep.size();
        }
        return array->size();
    }
    // 读取文件内容
    static bool ReadFile(std::string &filename, std::string *buf)
    {
        std::ifstream ifs(filename.c_str(), std::ios::binary);
        if (ifs.is_open() == false)
        {
            ERR_LOG("OPEN %s FILE FAILED!", filename.c_str());
            ifs.close();
            return false;
        }
        ssize_t fsize = 0;
        ifs.seekg(0, ifs.end); // 跳转读位置到末尾
        fsize = ifs.tellg();   // 获取当前读位置相对于起始位置的偏移量，从末尾偏移刚好就是文件大小
        ifs.seekg(0, ifs.beg); // 跳转到起始位置
        buf->resize(fsize);    // 开辟文件大小的空间
        ifs.read(&(*buf)[0], fsize);
        if (ifs.good() == false)
        {
            ERR_LOG("READ %s FILE FAILED!", filename.c_str());
            ifs.close();
            return false;
        }
        ifs.close();
        return true;
    }
    // 向文件写入数据
    static bool WriteFile(std::string &filename, const std::string &buf)
    {
        std::ofstream ofs(filename, std::ios::binary | std::ios::trunc); // trunc为清空文件重新写入，app为在当前文件内容后面追加
        if (ofs.is_open() == false)
        {
            ERR_LOG("OPEN %s FILE FAILED!", filename.c_str());
            ofs.close();
            return false;
        }
        ofs.write(buf.c_str(), buf.size());
        if (ofs.good() == false)
        {
            ERR_LOG("WRITE %s FILE FAILED!", filename.c_str());
            ofs.close();
            return false;
        }
        ofs.close();
        return true;
    }
    // URL编码,避免URl中资源路径与查询字符串中的特殊字符和HTTP请求中的特殊字符产生歧义
    // 编码格式:将特殊字符的ascii值，转换为两个16进制字符，前缀%  C++ -> C%2B%22B
    //   不编码的特殊字符： RFC3986文档规定 . - _ ~ 字母 ，数字属于绝对不编码字符
    // RFC3986文档规定 编码格式：%HH
    // W3C标准中规定，查询字符串中的空格，需要编码为+ ，解码则是+转为空格
    static std::string UrlEncode(const std::string url, bool convert_space_to_plus)
    {
        std::string res;
        for (auto &c : url)
        {
            if (c == '.' || c == '-' || c == '_' || c == '~' || isalnum(c))
            {
                res += c;
                continue;
            }
            if (c == ' ' && convert_space_to_plus)
            {
                res += '+';
                continue;
            }
            // 剩下的字符都是需要编码成为%HH 格式
            char tmp[4] = {0};
            snprintf(tmp, 4, "%%%02X", c);
            res += tmp;
        }
        return res;
    }
    static char HEXTOI(char c)
    {
        if (c >= '0' && c <= '9')
        {
            return c - '0';
        }
        else if (c >= 'a' && c <= 'z')
        {
            return c - 'a' + 10;
        }
        else if (c >= 'A' && c <= 'Z')
        {
            return c - 'A' + 10;
        }
        return -1;
    }
    // URL解码
    static std::string UrlDecode(const std::string url, bool convert_plus_to_space)
    {
        std::string res;
        for (int i = 0; i < url.size(); i++)
        {
            if (url[i] == '+' && convert_plus_to_space)
            {
                res += ' ';
                continue;
            }
            if (url[i] == '%' && (i + 2) < url.size())
            {
                char v1 = HEXTOI(url[i + 1]);
                char v2 = HEXTOI(url[i + 2]);
                char s = v1 * 16 + v2;
                res += s;
                i += 2;
                continue;
            }
            res += url[i];
        }
        return res;
    }
    // 响应状态码的描述信息获取
    static std::string StatuDesc(int statu)
    {
        auto it = _statu_msg.find(statu);
        if (it != _statu_msg.end())
        {
            return it->second;
        }
        return "Unkown";
    }
    // 根据文件后缀名获取文件mime
    static std::string ExtMime(const std::string &filename)
    {

        // 先获取文件扩展名
        auto pos = filename.find_last_of('.');
        if (pos == std::string::npos)
        {
            return "application/octet-stream";
        }
        // 根据扩展名，获取mime
        std::string ext = filename.substr(pos);
        auto it = _mime_msg.find(ext);
        if (it == _mime_msg.end())
        {
            return "application/octet-stream";
        }
        return it->second;
    }
    // 判断一个文件是否是一个目录
    static bool IsDirectory(const std::string &filename)
    {
        struct stat st;
        int ret = stat(filename.c_str(), &st);
        if (ret < 0)
        {
            return false;
        }
        return S_ISDIR(st.st_mode);
    }
    // 判断一个文件是否是一个普通文件
    static bool IsRegular(const std::string &filename)
    {
        struct stat st;
        int ret = stat(filename.c_str(), &st);
        if (ret < 0)
        {
            return false;
        }
        return S_ISREG(st.st_mode);
    }
    // http请求的资源路径有效性判断
    static bool ValidPath(const std::string &path)
    {
        std::vector<std::string> subdir;
        Split(path, "/", &subdir);
        int level = 0;
        for (auto &dir : subdir)
        {
            if (dir == "..")
            {
                level--;
                if (level < 0)
                {
                    return false;
                }
                continue;
            }
            level++;
        }
        return true;
    }
};

class HttpRequest
{
public:
    std::string _method;                                   // 请求方法
    std::string _path;                                     // 资源路径
    std::string _version;                                  // 协议版本
    std::string _body;                                     // 请求正文
    std::smatch _matches;                                  // 资源路径的正则提取数据
    std::unordered_map<std::string, std::string> _headers; // 头部字段
    std::unordered_map<std::string, std::string> _params;  // 查询字符串
public:
    HttpRequest() : _version("HTTP/1.1") {}
    void ReSet()
    {
        _method.clear();
        _path.clear();
        _version = "HTTP/1.1";
        _body.clear();
        _headers.clear();
        _params.clear();
        std::smatch match;
        _matches.swap(match);
    }
    // 插入头部字段
    void SetHeader(const std::string &key, const std::string &val)
    {
        _headers.insert({key, val});
    }
    // 判断是否存在指定头部字段
    bool HasHeader(const std::string &key)
    {
        auto it = _headers.find(key);
        if (it == _headers.end())
        {
            return false;
        }
        return true;
    }
    // 获取指定头部字段的值
    std::string GetHeader(const std::string &key)
    {
        auto it = _headers.find(key);
        if (it == _headers.end())
        {
            return "";
        }
        return it->second;
    }
    // 插入查询字符串
    void SetParam(const std::string &key, const std::string &val)
    {
        _params.insert({key, val});
    }
    // 判断是否有指定的查询字符串
    bool HasParam(const std::string &key)
    {
        auto it = _params.find(key);
        if (it == _params.end())
        {
            return false;
        }
        return true;
    }
    // 获取指定的查询字符串
    std::string GetParam(const std::string &key)
    {
        auto it = _params.find(key);
        if (it == _params.end())
        {
            return "";
        }
        return it->second;
    }
    // 获取正文长度
    size_t ContentLength()
    {
        if (!HasHeader("Content-Length"))
        {
            return 0;
        }
        std::string str = GetHeader("Content-Length");
        return std::stol(str);
    }
    // 判断是否是短链接
    bool Close()
    {
        // 没有Connection字段，或者有Connection但是值是close，则都是短连接，否则就是长连接
        if (HasHeader("Connection") == true && GetHeader("Connection") == "keep-alive")
        {
            return false;
        }
        return true;
    }
};
class HttpResponse
{
public:
    int _statu;
    bool _redirect_flag;
    std::string _body;
    std::string _redirect_url;
    std::unordered_map<std::string, std::string> _headers;

public:
    HttpResponse() : _statu(200), _redirect_flag(false) {}
    HttpResponse(int statu) : _statu(statu), _redirect_flag(false) {}
    void ReSet()
    {
        _statu = 200;
        _redirect_flag = false;
        _body.clear();
        _redirect_url.clear();
        _headers.clear();
    }
    // 插入头部字段
    void SetHeader(const std::string &key, const std::string &val)
    {
        _headers.insert({key, val});
    }
    // 判断是否存在指定头部字段
    bool HasHeader(const std::string &key)
    {
        auto it = _headers.find(key);
        if (it == _headers.end())
        {
            return false;
        }
        return true;
    }
    // 获取指定头部字段的值
    std::string GetHeader(const std::string &key)
    {
        auto it = _headers.find(key);
        if (it == _headers.end())
        {
            return "";
        }
        return it->second;
    }
    void SetContent(const std::string &body, const std::string &type)
    {
        _body = body;
        SetHeader("Content-Type", type);
    }
    void SetRedirect(std::string &url, int statu = 302)
    {
        _statu = statu;
        _redirect_flag = true;
        _redirect_url = url;
    }
    // 判断是否是短链接
    bool Close()
    {
        // 没有Connection字段，或者有Connection但是值是close，则都是短连接，否则就是长连接
        if (HasHeader("Connection") == true && GetHeader("Connection") == "keep-alive")
        {
            return false;
        }
        return true;
    }
};
typedef enum
{
    RECV_HTTP_ERR,
    RECV_HTTP_LINE,
    RECV_HTTP_HEAD,
    RECV_HTTP_BODY,
    RECV_HTTP_OVER
} HttpRecvStatu;

#define MAX_LINE 8192
class HttpContext
{
private:
    int _resp_statu;           // 响应状态码
    HttpRecvStatu _recv_statu; // 当前接收及解析的阶段状态
    HttpRequest _request;      // 已经解析得到的请求信息
private:
    bool RecvHttpLine(Buffer *buf)
    {
        if (_recv_statu != RECV_HTTP_LINE)
            return false;
        // 1.获取一行数据，以'\n'为截止符进行读取，没找到则读取为0
        std::string line = buf->GetLineAndPop();
        // 2.需要考虑的一些要素：缓冲区中的数据不足一行，获取的一行数据超大
        if (line.size() == 0) // 缓冲区数据不足一行，
        {
            // 则需要判断缓冲区的可读数据长度，如果数据很长了都不足一行，这是有问题的
            if (buf->ReadAbleSize() > MAX_LINE)
            {
                _recv_statu = RECV_HTTP_ERR;
                _resp_statu = 414; // URL TOO LONG
                return false;
            }
            // 缓冲区中的数据不足一行，但也不是很多，就等等新数据的到来
            return true;
        }
        if (line.size() > MAX_LINE)
        {
            _recv_statu = RECV_HTTP_ERR;
            _resp_statu = 414; // URL TOO LONG
            return false;
        }
        bool ret = ParseHttpLine(line);
        if (ret == false)
        {
            return false;
        }
        // ⾸⾏处理完毕，进⼊头部获取阶段
        _recv_statu = RECV_HTTP_HEAD;
        return true;
    }
    bool ParseHttpLine(const std::string &line)
    {
        std::regex e("(GET|HEAD|POST) ([^?]+)(?:\\?(.*))? (HTTP/1\\.[01])(?:\n|\r\n)?");
        std::smatch match;
        bool ret = std::regex_match(line, match, e);
        // 0 : GET /bitejiuyeke/login?user=xiaoming&pass=123123 HTTP/1.1
        // 1 : GET
        // 2 : /bitejiuyeke/login
        // 3 : user=xiaoming&pass=123123
        // 4 : HTTP/1.1
        // 请求⽅法的获取
        _request._method = match[1];
        std::transform(_request._method.begin(), _request._method.end(), _request._method.begin(), ::toupper); // toupper是一个全局的接口所以前面带::
        std::transform(_request._method.begin(), _request._method.end(),
                       _request._method.begin(), ::toupper); // 将方法变为大写
        _request._path = Util::UrlDecode(match[2], false);
        _request._version = match[4];
        std::string query_string = match[3];
        std::vector<std::string> query_string_array;
        Util::Split(query_string, "&", &query_string_array);
        for (auto &i : query_string_array)
        {
            ssize_t pos = i.find("=");
            if (pos == std::string::npos)
            {
                _recv_statu = RECV_HTTP_ERR;
                _resp_statu = 400;
                return false;
            }
            std::string key = Util::UrlDecode(i.substr(0, pos), true);
            std::string val = Util::UrlDecode(i.substr(pos + 1), true);
            _request.SetParam(key, val);
        }
        return true;
    }
    bool ParseHttpHead(std::string &line)
    {
        // key: val
        if (line.back() == '\n')
        {
            line.pop_back(); // 末尾是换行符则去掉换行符
        }
        if (line.back() == '\r')
        {
            line.pop_back(); // 末尾是回车则去掉回车字符
        }
        size_t pos = line.find(": ");
        if (pos == std::string::npos)
        {
            _recv_statu = RECV_HTTP_HEAD;
            _resp_statu = 400;
            return false;
        }
        std::string key = line.substr(0, pos);
        std::string val = line.substr(pos + 2);
        _request.SetHeader(key, val);
        return true;
    }
    bool RecvHttpHead(Buffer *buf)
    {
        if (_recv_statu != RECV_HTTP_HEAD)
            return false;
        while (1)
        {
            // 1.获取一行数据，以'\n'为截止符进行读取，没找到则读取为0
            std::string line = buf->GetLineAndPop();
            // 2.需要考虑的一些要素：缓冲区中的数据不足一行，获取的一行数据超大
            if (line.size() == 0) // 缓冲区数据不足一行，
            {
                // 则需要判断缓冲区的可读数据长度，如果数据很长了都不足一行，这是有问题的
                if (buf->ReadAbleSize() > MAX_LINE)
                {
                    _recv_statu = RECV_HTTP_ERR;
                    _resp_statu = 414; // URL TOO LONG
                    return false;
                }
                // 缓冲区中的数据不足一行，但也不是很多，就等等新数据的到来
                return true;
            }
            if (line.size() > MAX_LINE)
            {
                _recv_statu = RECV_HTTP_ERR;
                _resp_statu = 414; // URL TOO LONG
                return false;
            }
            if (line == "\n" || line == "\r\n")
            {
                break;
            }
            bool ret = ParseHttpHead(line);
            if (ret == false)
            {
                return false;
            }
        }
        // 头部处理完毕，进入正文获取阶段
        _recv_statu = RECV_HTTP_BODY;
        return true;
    }
    bool RecvHttpBody(Buffer *buf)
    {
        if (_recv_statu != RECV_HTTP_BODY)
        {
            return false;
        }
        // 1.获取正文长度
        ssize_t content_len = _request.ContentLength();
        if (content_len == 0)
        {
            // 没有正文，则请求接收解析完毕
            _recv_statu = RECV_HTTP_OVER;
            return true;
        }
        // 2.当前已经接受了多少正文，其实就是往_request._body中放了多少数据了
        ssize_t real_len = content_len - _request._body.size(); // 实际还需要接受的正文长度
        // 3.接受正文放到body中，但是也要考虑当前缓冲区中的数据，是否是全部的正文
        //  3.1 缓冲区中数据，包含了当前请求的所有正文，则取出所需的数据
        if (buf->ReadAbleSize() >= real_len)
        {
            _request._body.append(buf->ReadPosition(), real_len);
            buf->MoveReaderOffset(real_len);
            _recv_statu = RECV_HTTP_OVER;
            return true;
        }
        // 3.2缓冲区中的数据，无法满足当前所需正文，数据不足，取出数据，然后等待新的数据到来
        _request._body.append(buf->ReadPosition(), buf->ReadAbleSize());
        buf->MoveReaderOffset(buf->ReadAbleSize());
        return true;
    }

public:
    HttpContext() : _resp_statu(200), _recv_statu(RECV_HTTP_LINE)
    {
    }
    void Reset()
    {
        _resp_statu = 200;
        _recv_statu = RECV_HTTP_LINE;
        _request.ReSet();
    }
    int RespStatu()
    {
        return _resp_statu;
    }
    HttpRecvStatu RecvStatu()
    {
        return _recv_statu;
    }
    HttpRequest &Request()
    {
        return _request;
    }
    void RecvHttpRequest(Buffer *buf) // 接收并解析HTTP请求
    {
        switch (_recv_statu)
        {

        case RECV_HTTP_LINE:
            RecvHttpLine(buf);
        case RECV_HTTP_HEAD:
            RecvHttpHead(buf);
        case RECV_HTTP_BODY:
            RecvHttpBody(buf);
        }
        return;
    }
};
class HttpServer
{
private:
    using Handler = std::function<void(const HttpRequest &, HttpResponse *)>;
    using Handlers = std::vector<std::pair<std::regex, Handler>>;
    Handlers _get_route;
    Handlers _post_route;
    Handlers _put_route;
    Handlers _delete_route;
    std::string _basedir; // 静态资源根目录
    TcpServer _server;

private:
    void ErrorHandler(const HttpRequest &req, HttpResponse *resp)
    {
        // 组织一个错误展示界面
        std::string body;
        body += "<html>";
        body += "<head>";
        body += "<meta http-equiv='Content-Type' content='text/html;charset=utf-8'>";
        body += "</head>";
        body += "<body>";
        body += "<h1>";
        body += std::to_string(resp->_statu);
        body += " ";
        body += Util::StatuDesc(resp->_statu);
        body += "</h1>";
        body += "</body>";
        body += "</html>";
        // 2. 将页面数据，当作响应正文，放入resp中
        resp->SetContent(body, "text/html");
    }
    void WriteResponse(const PtrConnection &conn, HttpRequest &req, HttpResponse &resp) // 将HttpResponse中的要素按照http协议格式进行组织，发送
    {
        // 1.先完善头部字段
        if (req.Close() == true)
        {
            resp.SetHeader("Connection", "close");
        }
        else
        {
            resp.SetHeader("Connection", "keep-alive");
        }
        if (resp._body.empty() == false && resp.HasHeader("Content-Length") == false)
        {
            resp.SetHeader("Content-Length", std::to_string(resp._body.size()));
        }
        if (resp._body.empty() == false && resp.HasHeader("Content-Type") == false)
        {
            resp.SetHeader("Content-Type", "application/octet-stream");
        }
        if (resp._redirect_flag = true)
        {
            resp.SetHeader("Location", resp._redirect_url);
        }
        // 2.将resp中的要素，按照http协议格式进行组织
        std::stringstream resp_str;
        resp_str << req._version << " " << std::to_string(resp._statu) << " " << Util::StatuDesc(resp._statu) << "\r\n";
        for (auto &it : resp._headers)
        {
            resp_str << it.first << ": " << it.second << "\r\n";
        }
        resp_str << "\r\n";
        resp_str << resp._body;
        // 3.发送数据
        conn->Send(resp_str.str().c_str(), resp_str.str().size());
    }
    bool IsFileHandler(HttpRequest &req) // 静态资源的请求处理
    {
        // DBG_LOG("进入判断静态资源");
        //  1.必须设置静态资源根目录
        if (_basedir.empty())
        {
            return false;
        }
        // 2.请求方法必须是GET/HEAD
        if (req._method != "GET" && req._method != "HEAD")
        {
            return false;
        }
        // 3.请求资源路径必须是一个合法路径
        if (Util::ValidPath(req._path) == false)
        {
            return false;
        }
        // 4.请求的资源必须存在，且是一个普通文件
        // 不要忘了前缀的相对根目录，也就是将请求路径转换为实际存在的路径， /image/3.png -> ./wwwroot/image/3.png
        std::string req_path = _basedir + req._path; // 为了避免直接修改请求的资源路径，因此定义⼀个临时对象
        if (req._path.back() == '/')
        {
            req_path += "index.html";
        }
        if (Util::IsRegular(req_path) == false)
        {
            return false;
        }
        return true;
    }
    // 静态资源的请求处理 -- 将静态资源文件的数据读取出来，放到rsp中的_body中，并设置mime
    void FileHandler(HttpRequest &req, HttpResponse *resp)
    {
        // 有一种请求比较特殊--目录，/ ， image/ ， 这种情况给后边默认追加一个index.html
        std::string req_str = _basedir + req._path; // 为了避免直接修改请求的资源路径，因此定义一个临时对象
        if (req._path.back() == '/')
        {
            req_str += "index.html";
        }
        bool ret = Util::ReadFile(req_str, &resp->_body);
        if (ret == false)
        {
            return;
        }
        std::string mime = Util::ExtMime(req_str);
        resp->SetHeader("Content-Type", mime);
        return;
    }
    void Dispatcher(HttpRequest &req, HttpResponse *resp, Handlers handlers) // 功能性请求的分类处理
    {
        // 在对应请求方法的路由表中，查找是否含有对应资源请求的处理函数，有则调用，没有则发送404
        // 思想：路由表存储的是键值对 --正则表达式&处理函数
        // 使用正则表达式，对请求的资源进行正则匹配，匹配成功就使用对应函数进行处理
        //   /number/(\d+)       /number/12345
        for (auto &handler : handlers)
        {
            const std::regex &re = handler.first; // std::regex re(handler.first) , 比起这个节省了开销，降低了内存开销
            const Handler &functor = handler.second;
            bool ret = std::regex_match(req._path, req._matches, re);
            if (ret == false)
            {
                continue;
            }
            return functor(req, resp); // 传入请求信息，和空的resp , 执行处理函数
        }
        resp->_statu = 404;
    }
    void Route(HttpRequest &req, HttpResponse *resp)
    {
        // 1.对请求进行分辨，是一个静态资源请求，还是一个功能性请求
        // 静态资源请求 ，则进行静态资源的处理
        // 功能性请求，则需要通过几个请求路由表来确定是否有处理函数
        // 既不是静态资源请求，也没有设置对应的功能性请求处理函数，就返回405- Method Not Allowed
        if (IsFileHandler(req) == true)
        {
            // 是一个静态资源请求，则进行静态资源请求的处理
            return FileHandler(req, resp);
        }
        if (req._method == "GET" || req._method == "HEAD")
        {
            return Dispatcher(req, resp, _get_route);
        }
        else if (req._method == "PUT")
        {
            return Dispatcher(req, resp, _put_route);
        }
        else if (req._method == "POST")
        {
            return Dispatcher(req, resp, _post_route);
        }
        else if (req._method == "DELETE")
        {
            return Dispatcher(req, resp, _delete_route);
        }
        resp->_statu = 405; // Method Not Allowed
        return;
    }
    void OnConnected(const PtrConnection &conn) // 设置上下文
    {
        conn->SetContext(HttpContext());
        DBG_LOG("NEW CONNECTION: %p", conn.get());
    }
    void OnMessage(const PtrConnection &conn, Buffer *buffer) // 缓冲区数据解析+处理
    {

        while (buffer->ReadAbleSize() > 0)
        {
            // 1.获取上下文
            HttpContext *context = conn->GetContext()->get<HttpContext>();
            // 2.通过上下文对缓冲区数据进行解析，得到HttpRequest对象
            // 1. 如果缓冲区的数据解析出错，就直接回复出错响应
            // 2. 如果解析正常，且请求已经获取完毕，才开始去进⾏处理
            context->RecvHttpRequest(buffer);
            HttpRequest &req = context->Request();

            HttpResponse resp(context->RespStatu());
            if (context->RespStatu() >= 400)
            {
                ErrorHandler(req, &resp);                         // 填充一个错误显示页面数据到resp中
                WriteResponse(conn, req, resp);                   // 组织响应发送给客户端
                buffer->MoveReaderOffset(buffer->ReadAbleSize()); // 由于请求已经错误，将缓冲区直接清空
                conn->Shutdown();                                 // 关闭连接
                conn->Shutdown();                                 // 关闭连接
                return;
            }
            if (context->RecvStatu() != RECV_HTTP_OVER)
            {
                // 当前数据还没有接受完整，则退出，等新数据到来再重新继续处理
                DBG_LOG("当前数据还没有接受完整，则退出，等新数据到来再重新继续处理:%d", context->RecvStatu());
                return;
            }
            // 3.请求路由+业务处理
            Route(req, &resp);
            if (resp._statu >= 400)
            {
                ErrorHandler(req, &resp);                         // 填充一个错误显示页面数据到resp中
                WriteResponse(conn, req, resp);                   // 组织响应发送给客户端
                context->Reset();                                 // 由于请求已经错误，将上下文状态初始化，避免死循环
                buffer->MoveReaderOffset(buffer->ReadAbleSize()); // 由于请求已经错误，将缓冲区直接清空
                conn->Shutdown();                                 // 关闭连接
                return;
            }
            // 4.对HttpResponse进行组织发送
            WriteResponse(conn, req, resp);
            // 5.重置上下文
            context->Reset();
            // 6.根据长短连接判断是否关闭链接或者继续处理
            if (resp.Close() == true)
            {
                conn->Shutdown();
            }
        }
    }

public:
    HttpServer(int port, int timeout = DEFAULT_TIMEOUT) : _server(port)
    {
        std::cout << "创建一个端口号8080的服务器" << std::endl;
        _server.EnableInactiveRelease(timeout);
        _server.SetConnectionCallback(std::bind(&HttpServer::OnConnected, this, std::placeholders::_1));
        _server.SetMessageCallback(std::bind(&HttpServer::OnMessage, this, std::placeholders::_1, std::placeholders::_2));
    }
    void Get(const std::string &pattern, const Handler &handler)
    {
        _get_route.push_back({std::regex(pattern), handler});
    }
    void Post(const std::string &pattern, const Handler &handler)
    {
        _post_route.push_back({std::regex(pattern), handler});
    }
    void Put(const std::string &pattern, const Handler &handler)
    {
        _put_route.push_back({std::regex(pattern), handler});
    }
    void Delete(const std::string &pattern, const Handler &handler)
    {
        _delete_route.push_back({std::regex(pattern), handler});
    }
    void SetBaseDir(std::string path)
    {
        std::cout << path << std::endl;
        assert(Util::IsDirectory(path) == true);
        _basedir = path;
    }
    void SetThreadCount(int count)
    {
        _server.SetThreadCount(count);
    }
    void Listen()
    {
        _server.Start();
    }
};