#include <vector>
#include <iostream>
#include <string>
#include <unordered_map>
#include <unistd.h>
#include <fcntl.h>
#include <functional>
#include <sys/eventfd.h>
#include <signal.h>
#include <sys/timerfd.h>
#include <sys/socket.h>
#include <sys/epoll.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <memory>
#include <condition_variable>
#include <thread>
#include <mutex>
#include <cstdint>
#include <cassert>
#include <ctime>
#include <cstring>
#define INF 0
#define DBG 1
#define WAR 2
#define ERR 3
#define FAT 4
#define LOG_LEVEL DBG
#define LOG(level, fmt, ...)                                                                                            \
    do                                                                                                                  \
    {                                                                                                                   \
        if (level < LOG_LEVEL)                                                                                          \
            break;                                                                                                      \
        time_t t = time(NULL);                                                                                          \
        struct tm *tmm;                                                                                                 \
        tmm = localtime(&t);                                                                                            \
        char tmp[32] = {0};                                                                                             \
        strftime(tmp, 31, "%H:%M:%S", tmm);                                                                             \
        fprintf(stdout, "[%p]-[%s]-[%s:%d] " fmt "\n", (void *)pthread_self(), tmp, __FILE__, __LINE__, ##__VA_ARGS__); \
    } while (0)
#define INF_LOG(fmt, ...) LOG(INF, fmt, ##__VA_ARGS__)
#define DBG_LOG(fmt, ...) LOG(DBG, fmt, ##__VA_ARGS__)
#define WAR_LOG(fmt, ...) LOG(WAR, fmt, ##__VA_ARGS__)
#define ERR_LOG(fmt, ...) LOG(ERR, fmt, ##__VA_ARGS__)
#define BUFFER_DEFAULT_SIZE 1024
class Buffer
{
private:
    std::vector<char> _buffer; // 用vector进行内存管理
    uint64_t _reader_idx;      // 写偏移
    uint64_t _writer_idx;      // 读偏移

public:
    Buffer() : _buffer(BUFFER_DEFAULT_SIZE), _reader_idx(0), _writer_idx(0)
    {
    }
    ~Buffer() {}
    char *begin() { return &*_buffer.begin(); }
    // 获取当前写入起始地址
    char *WritePosition()
    {
        return begin() + _writer_idx;
    }
    // 获取当前读取起始地址
    char *ReadPosition()
    {
        return begin() + _reader_idx;
    }
    // 获取可读数据大小
    uint64_t ReadAbleSize()
    {
        return _writer_idx - _reader_idx;
    }
    // 获取缓冲区起始空闲空间大小--读偏移之前的空闲空间
    uint64_t HeadIdleSize()
    {
        return _reader_idx;
    }
    // 获取缓冲区末尾空闲空间大小--写偏移之后的空闲空间
    uint64_t TailIdleSize()
    {
        return _buffer.size() - _writer_idx;
    }
    // 将读偏移向后移动
    void MoveReaderOffset(uint64_t len)
    {
        if (len == 0)
            return;
        assert(len <= ReadAbleSize());
        _reader_idx += len;
    }
    // 将写偏移向后移动
    void MoveWriterOffset(uint64_t len)
    {
        assert(len <= TailIdleSize());
        _writer_idx += len;
    }
    // 确保可写空间足够(整体空闲空间够了就移动数据，否则就扩容)
    void EnsureWriteSpace(uint64_t len)
    {
        // 末尾空间大小足够，直接返回
        if (TailIdleSize() >= len)
        {
            return;
        } // 末尾空间+起始空间大小足够的话，将数据移到起始位置
        else if (TailIdleSize() + HeadIdleSize() >= len)
        {
            // 将数据移到起始位置
            uint64_t rsz = ReadAbleSize();                            // 数据大小先保存起来
            std::copy(ReadPosition(), ReadPosition() + rsz, begin()); // 把可读数据拷贝到起始位置
            _reader_idx = 0;                                          // 读偏移归0
            _writer_idx = rsz;                                        // 写偏移就是数据大小
        }
        else
        {
            // 末尾+起始空间大小不够，直接进行扩容
            _buffer.resize(len + _writer_idx);
        }
    }
    // 写入数据
    void Write(const void *data, uint64_t len)
    {
        EnsureWriteSpace(len);
        const char *d = (const char *)data;
        std::copy(d, d + len, WritePosition());
    }
    void WritePush(const void *data, uint64_t len)
    {
        Write(data, len);
        MoveWriterOffset(len);
    }
    void WriteString(const std::string &data)
    {
        Write(data.c_str(), data.size());
    }
    void WriteStringAndPush(const std::string &data)
    {
        WriteString(data.c_str());
        MoveWriterOffset(data.size());
    }
    void WriteBuffer(Buffer &data)
    {
        Write(data.ReadPosition(), data.ReadAbleSize());
    }
    void WriteBufferAndPush(Buffer &data)
    {
        WriteBuffer(data);
        MoveWriterOffset(data.ReadAbleSize());
    }
    char *FindCRLF()
    {
        void *res = memchr(ReadPosition(), '\n', ReadAbleSize());
        return (char *)res;
    }
    std::string GetLine()
    {
        char *pos = FindCRLF();
        if (pos == NULL)
        {
            return "";
        }
        return ReadAsString(pos - ReadPosition() + 1);
    }
    std::string GetLineAndPop()
    {
        std::string str = GetLine();
        MoveReaderOffset(str.size());
        return str;
    }
    // 读取数据
    void Read(char *buffer, uint64_t len)
    {
        assert(len <= ReadAbleSize());
        std::copy(ReadPosition(), ReadPosition() + len, buffer);
    }
    void ReadAndPop(char *buffer, uint64_t len)
    {
        Read(buffer, len);
        MoveReaderOffset(len);
    }
    std::string ReadAsString(uint64_t len)
    {
        assert(len <= ReadAbleSize());
        std::string str;
        str.resize(len);
        Read(&str[0], len);
        return str;
    }
    std::string ReadAsStringAndPop(uint64_t len)
    {
        std::string str = ReadAsString(len);
        MoveReaderOffset(len);
        return str;
    }
    // 清空缓冲区
    void Clear()
    {
        _writer_idx = 0;
        _reader_idx = 0;
        _buffer.clear();
    }
};

#define MAX_SIZE 1024
class Socket
{
private:
    int _sockfd;

public:
    Socket() : _sockfd(-1) {}
    Socket(int fd) : _sockfd(fd) {}
    ~Socket()
    {
        Close();
    }
    int Fd() { return _sockfd; }
    // 创建套接字
    bool Create()
    {
        _sockfd = socket(AF_INET, SOCK_STREAM, 0);
        if (_sockfd < 0)
        {
            ERR_LOG("Create Socket Failed");
            return false;
        }
        return true;
    }
    // 保定地址信息
    bool Bind(const std::string &ip, uint16_t port)
    {
        struct sockaddr_in addr;
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        addr.sin_addr.s_addr = inet_addr(ip.c_str());
        socklen_t len = sizeof(addr);
        int ret = bind(_sockfd, (struct sockaddr *)&addr, len);
        if (ret < 0)
        {
            ERR_LOG("Bind Socket Failed");
            return false;
        }
        return true;
    }
    // 开始监听
    bool Listen(int backlog = MAX_SIZE)
    {
        int ret = listen(_sockfd, backlog);
        if (ret < 0)
        {
            ERR_LOG("Socket Listen Failed");
            return false;
        }
        return true;
    }
    // 向服务器发起连接
    bool Connect(const std::string &ip, uint16_t port)
    {
        struct sockaddr_in addr;
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        addr.sin_addr.s_addr = inet_addr(ip.c_str());
        socklen_t len = sizeof(addr);
        int ret = connect(_sockfd, (struct sockaddr *)&addr, len);
        if (ret < 0)
        {
            ERR_LOG("Connect Socket Failed");
            return false;
        }
        return true;
    }
    // 获取新连接
    int Accept()
    {
        int newfd = accept(_sockfd, NULL, NULL);
        if (newfd < 0)
        {
            ERR_LOG("Accept Failed!");
            return -1;
        }
        return newfd;
    }
    // 接受数据
    ssize_t Recv(void *buf, ssize_t len, int flag = 0)
    {
        int ret = recv(_sockfd, buf, len, flag);
        if (ret <= 0)
        { // EAGAIN代表非阻塞下，缓冲区中没有数据了
            // 在阻塞的时候 ，被信号打断了
            if (errno == EAGAIN || errno == EINTR)
            {
                return 0; // 本次没有接收到数据
            }
            ERR_LOG("Socket Recv Failed!");
            return -1;
        }
        return ret; // 实际数据长度
    }
    ssize_t NonBlockRecv(void *buf, ssize_t len)
    {
        if (len == 0)
            return 0;
        return Recv(buf, len, MSG_DONTWAIT); // 非阻塞
    }
    // 发送数据
    ssize_t Send(const char *buf, ssize_t len, int flag = 0)
    {
        int ret = send(_sockfd, buf, len, flag);
        if (ret < 0)
        {
            if (errno == EAGAIN || errno == EINTR)
            {
                return 0;
            }
            ERR_LOG("Socket Send Failed");
            return -1;
        }
        return ret;
    }
    ssize_t NonBlockSend(const char *buf, ssize_t len)
    {
        if (len == 0)
            return 0;
        return Send(buf, len, MSG_DONTWAIT); // 非阻塞
    }
    // 关闭套接字
    void Close()
    {
        if (_sockfd != -1)
        {
            close(_sockfd);
            _sockfd = -1;
        }
    }
    // 创建一个服务端连接
    bool CreateServer(uint16_t port, const std::string &ip = "0.0.0.0", bool flag = 0)
    {
        if (Create() == false)
            return false;
        if (flag)
            NonBlock();
        ReuseAddress();
        if (Bind(ip, port) == false)
            return false;
        if (Listen() == false)
            return false;
        return true;
    }
    // 创建一个客户端连接
    bool CreateClient(const std::string &ip, uint16_t port)
    {
        if (Create() == false)
            return false;
        if (Connect(ip, port) == false)
            return false;
        return true;
    }
    // 设置套接字选项--开启地址端口重用
    void ReuseAddress()
    {
        int val = 1;
        setsockopt(_sockfd, SOL_SOCKET, SO_REUSEADDR, (void *)&val, sizeof(val));
        val = 1;
        setsockopt(_sockfd, SOL_SOCKET, SO_REUSEPORT, (void *)&val, sizeof(val));
    }
    // 设置套接字选项--非阻塞
    void NonBlock()
    {
        int flag = fcntl(_sockfd, F_GETFL, 0);
        fcntl(_sockfd, F_SETFL, flag | O_NONBLOCK);
    }
};

class Poller;
class EventLoop;
class Channel
{
private:
    int _fd;
    uint32_t _event;  // 当前需要监控的事件
    uint32_t _revent; // 当前连接触发的事件
    EventLoop *_loop;
    using EventCallback = std::function<void()>;
    EventCallback _read_callback;  // 可读事件被触发的回调函数
    EventCallback _write_callback; // 可写事件被触发的回调函数
    EventCallback _error_callback; // 错误事件被触发的回调函数
    EventCallback _close_callback; // 连接断开事件被触发的回调函数
    EventCallback _event_callback; // 任意事件被触发的回调函数
public:
    Channel(int fd, EventLoop *loop) : _fd(fd), _event(0), _revent(0), _loop(loop) {}
    int Fd()
    {
        return _fd;
    }
    ~Channel() {}
    uint32_t GetEvent()
    {
        return _event;
    }
    void SetRevent(uint32_t event)
    {
        _revent = event;
    }
    void SetReadCallback(const EventCallback &cb)
    {
        _read_callback = cb;
    }
    void SetWriteCallback(const EventCallback &cb)
    {
        _write_callback = cb;
    }
    void SetErrorCallback(const EventCallback &cb)
    {
        _error_callback = cb;
    }
    void SetCloseCallback(const EventCallback &cb)
    {
        _close_callback = cb;
    }
    void SetEventCallback(const EventCallback &cb)
    {
        _event_callback = cb;
    }
    bool ReadAble() // 当前是否可读
    {
        return _event & EPOLLIN;
    }
    bool WriteAble() // 当前是否可读
    {
        return _event & EPOLLOUT;
    }
    void EnableRead() // 启动读事件监控
    {
        _event |= EPOLLIN; // 后面会添加到EventLoop的事件监控中
        Update();
    }
    void EnableWrite() // 启动写事件监控
    {
        _event |= EPOLLOUT; // 后面会添加到EventLoop的事件监控中
        Update();
    }
    void DisableRead() // 关闭读事件监控
    {
        _event &= ~EPOLLIN; // 后面会添加到EventLoop的事件监控中
        Update();
    }
    void DisableWrite() // 关闭写事件监控
    {
        _event &= ~EPOLLOUT; // 后面会添加到EventLoop的事件监控中
        Update();
    }
    void DisableAll() // 关闭所有事件监控
    {
        _event = 0; // 后面会添加到EventLoop的事件监控中
        Update();
    }
    void Update();
    void Remove();     // 移出监控
    void HandleEvent() // 事件处理，一旦连接触发了事件，就调用这个函数，自己触发了什么事件如何处理自己决定
    {
        if ((_revent & EPOLLIN) || (_revent & EPOLLRDHUP) || (_revent & EPOLLPRI))
        {
            if (_read_callback)
                _read_callback();
        }
        if (_revent & EPOLLOUT)
        {
            // 不管任何时间都要调用的回调函数
            if (_write_callback)
                _write_callback();
        }
        else if (_revent & EPOLLERR)
        {
            if (_error_callback)
                _error_callback(); // 一旦出错直接释放连接，因此要放到前边调用回调
        }
        else if (_revent & EPOLLHUP)
        {
            if (_close_callback)
                _close_callback();
        }
        if (_event_callback)
            _event_callback();
    }
};

#define MAX_EPOLLEVENTS 1024
class Poller
{
private:
    int _epfd;
    struct epoll_event _evs[MAX_EPOLLEVENTS];
    std::unordered_map<int, Channel *> _channels;
    // 对epoll的直接操作
    void Update(Channel *channel, int op)
    {
        int fd = channel->Fd();
        struct epoll_event ev;
        ev.data.fd = fd;
        ev.events = channel->GetEvent();
        int ret = epoll_ctl(_epfd, op, fd, &ev);
        if (ret < 0)
        {
            ERR_LOG("EPOLLCTL FAILED %d-%d" , _epfd , fd);
            return;
        }
    }
    // 判断一个Channel是否已经添加了事件监控
    bool HasChannel(Channel *channel)
    {
        auto it = _channels.find(channel->Fd());
        if (it == _channels.end())
        {

            return false;
        }
        return true;
    }

public:
    Poller()
    {
        _epfd = epoll_create1(0);
        if (_epfd < 0)
        {
            if (errno == EINTR)
            {
                ERR_LOG("EPOLL CREATE FAILED!!");
                abort();
            }
            ERR_LOG("EPOLL CREATE FAILED!");
        }
    }
    void UpdateEvent(Channel *channel)
    {
        if (!HasChannel(channel))
        { // 不存在，则添加事件
            Update(channel, EPOLL_CTL_ADD);
            int fd = channel->Fd();
            _channels.insert({fd, channel});
        }
        else // 存在，则修改
        {
            Update(channel, EPOLL_CTL_MOD);
        }
    }
    void RemoveEvent(Channel *channel)
    {
        auto it = _channels.find(channel->Fd());
        if (it != _channels.end())
        {
            _channels.erase(it);
        }
        Update(channel, EPOLL_CTL_DEL);
    }
    // 开始监控，返回活跃连接
    void Poll(std::vector<Channel *> *active)
    {
        int nfds = epoll_wait(_epfd, _evs, MAX_EPOLLEVENTS, -1);
        if (nfds < 0)
        {
            if (errno == EINTR)
            {
                return;
            }
            ERR_LOG("EPOLL WAIT ERROR:%s\n", strerror(errno));
            // abort();//退出程序
        }
        for (int i = 0; i < nfds; i++)
        {
            auto it = _channels.find(_evs[i].data.fd);
            assert(it != _channels.end());
            it->second->SetRevent(_evs[i].events); // 设置实际就绪事件
            active->push_back(it->second);
        }
    }
};

using TaskFunc = std::function<void()>;
using ReleaseFunc = std::function<void()>;
class TimerTask
{
private:
    uint64_t _id;      // 定时器任务对象id
    uint32_t _timeout; // 定时任务的超时时间
    TaskFunc _task_cb;
    ReleaseFunc _release;
    bool _cancle;

public:
    TimerTask(uint64_t id, uint32_t delay, const TaskFunc &cb) : _id(id), _timeout(delay), _task_cb(cb), _cancle(false)
    {
    }
    ~TimerTask()
    {

        if (_cancle == false)
        {
            INF_LOG("正在执行删除任务回调函数");
            _task_cb();
        }
        _release();
    }
    void SetCancel()
    {
        _cancle = true;
    }
    void SetRelease(const ReleaseFunc &cb)
    {
        _release = cb;
    }
    uint32_t DelayTime()
    {
        return _timeout;
    }
};
class TimeWheel
{
private:
    using WeakTask = std::weak_ptr<TimerTask>;
    using PtrTask = std::shared_ptr<TimerTask>;
    std::vector<std::vector<PtrTask>> _wheel;
    int _tick;     // 当前的秒针 ， 走到哪里释放哪里，  释放哪里就相当于执行哪里的任务。
    int _capacity; // 表盘最大数量---也就是最大延迟时间
    std::unordered_map<uint64_t, WeakTask> _timer;

    int _timerfd;
    EventLoop *_loop;
    std::unique_ptr<Channel> _timer_channel;

private:
    // 被设置的删除定时任务的回调函数
    void RemoveTimer(uint64_t id)
    {
        auto it = _timer.find(id);
        if (it != _timer.end())
        {
            _timer.erase(it);
        }
    }
    static int CreateTimerFd() // 创建定时器
    {
        int timefd = timerfd_create(CLOCK_MONOTONIC, 0);
        if (timefd < 0)
        {
            ERR_LOG("TIMERFD CREATE FAILED!");
            abort();
        }
        struct itimerspec itime;
        itime.it_value.tv_sec = 1; // 第一次超时时间为1秒
        itime.it_value.tv_nsec = 0;
        itime.it_interval.tv_sec = 1; // 第一次超时后，每次超时时间的间隔
        itime.it_interval.tv_nsec = 0;
        timerfd_settime(timefd, 0, &itime, NULL);
        return timefd;
    }
    // 这个函数应该每秒钟被执行一次，相当于秒针向后走一格---------到时执行函数
    void RunTimerTask()
    {
        _tick = (_tick + 1) % _capacity;
        // std::cout << _tick << std::endl;
        _wheel[_tick].clear(); // 清空指定位置的数组，就会把当前数组中保存的所有管理定时对象的shared_ptr释放掉。
    }
    uint64_t ReadTimefd() // 读取定时器文件描述符里的8字节数字，以便继续计时（每次时间到了后该描述符内被写入8字节数据，此时进行定时回调操作--读取8字节数据）
    {
        uint64_t times;
        int ret = read(_timerfd, &times, 8);
        if (ret < 0)
        {
            ERR_LOG("READ TIMERFD FAILED");
            abort();
        }
        return times;
    }
    void OnTime() // 定时回调操作--读取数据+执行到时间的任务
    {
        //根据实际超时的次数，执行对应的超时任务
        uint64_t times = ReadTimefd();
        for(int i = 0 ; i<times ; i++)
        {
            RunTimerTask();
        }
    }

    void TimeaddInLoop(uint64_t id, uint32_t delay, const TaskFunc &cb) // 添加定时任务
    {
        PtrTask pt(new TimerTask(id, delay, cb));
        pt->SetRelease(std::bind(&TimeWheel::RemoveTimer, this, id));
        int pos = (_tick + delay) % _capacity;
        _wheel[pos].push_back(pt);
        _timer[id] = WeakTask(pt);
    }
    void TimerRefreshInLoop(uint64_t id) // 刷新/延迟定时任务
    {
        // 通过保存的定时器对象的weak_ptr构造一个shared_ptr出来，添加到轮子中
        auto it = _timer.find(id);
        if (it == _timer.end())
        {
            return; // 没找到定时任务，无法刷新、延迟
        }
        PtrTask pt = it->second.lock(); // lock获取weak_ptr管理的对象对应的shared_ptr;
        int pos = (_tick + pt->DelayTime()) % _capacity;

        _wheel[pos].push_back(pt);
    }
    void TimerCancelInLoop(uint64_t id)
    {
        // 通过保存的定时器对象的weak_ptr构造一个shared_ptr出来，添加到轮子中

        auto it = _timer.find(id);
        if (it == _timer.end())
        {
            return; // 没找到定时任务，无法刷新、延迟
        }
        PtrTask pt = it->second.lock();
        if (pt == NULL)
            return;
        pt->SetCancel();
    }

public:
    TimeWheel(EventLoop *loop) : _capacity(60), _tick(0), _wheel(60), _loop(loop),
                                 _timerfd(CreateTimerFd()), _timer_channel(new Channel(_timerfd, _loop))
    {
        _timer_channel->SetReadCallback(std::bind(&TimeWheel::OnTime, this));
        _timer_channel->EnableRead(); // 启动读事件监控
    }
    // 定时器中有个_timers成员，定时器信息的操作有可能在多线程中进行，因此需要考虑线程安全问题
    // 如果不想加锁，那就把对定时器的所有操作，都放到一个线程中进行
    void Timeadd(uint64_t &id, uint32_t &delay, const TaskFunc &cb);
    void TimerCancel(uint64_t id);
    void TimerRefresh(uint64_t id);
    // 这个接口存在线程安全问题--这个接口实际不能被外界使用者调用，只能在模块内，在对应的EventLoop线程内执行
    bool HasTimer(uint64_t id)
    {
        auto it = _timer.find(id);
        if (it == _timer.end())
        {
            return false;
        }
        return true;
    }
};

class EventLoop
{
private:
    using Functor = std::function<void()>;
    std::thread::id _thread_id; // 线程ID
    int _event_fd;              // 唤醒IO事件监控可能导致的阻塞
    std::unique_ptr<Channel> _event_channel;
    Poller _poller;
    std::vector<Functor> _tasks;
    std::mutex _mutex;
    TimeWheel _timer_wheel;

private:
    void RunAllTask()
    {
        std::vector<Functor> functor;
        {
            std::unique_lock<std::mutex> lock(_mutex);
            _tasks.swap(functor);
        }
        for (auto &i : functor)
        {
            i();
        }
    }
    static int CreateEventFd()
    {
        int efd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
        if (efd < 0)
        {
            ERR_LOG("CREATE EVENTFD FAILED!");
            abort();
        }
        return efd;
    }
    void ReadEventfd()
    {
        uint64_t res;
        int ret = read(_event_fd, &res, sizeof(res));
        if (ret < 0)
        {
            // EINTR表示被信号打断 ，  EAGAIN表示无数据可读，这两种情况可以被原谅，其他错误不能被原谅
            if (errno == EINTR || errno == EAGAIN)
            {
                return;
            }
            ERR_LOG("READ EVENTFD FAILED!");
            abort();
        }
        return;
    }
    void WakeUpEventFd()
    {
        uint64_t val;
        int ret = write(_event_fd, &val, sizeof(val));
        if (ret < 0)
        {
            if (errno == EINTR)
            {
                return;
            }
            ERR_LOG("WRITE EVENTFD FAILED!");
            abort();
        }
        return;
    }

public:
    EventLoop() : _thread_id(std::this_thread::get_id()),
                  _event_fd(CreateEventFd()),
                  _event_channel(new Channel(_event_fd, this)),
                  _timer_wheel(this)
    {
        // 给eventfd添加可读事件回调函数，读取eventfd事件通知次数
        _event_channel->SetReadCallback(std::bind(&EventLoop::ReadEventfd, this));
        // 启动eventfd的读事件监控`
        _event_channel->EnableRead();
    }
    bool IsInLoop() // 判断当前线程是否是EventLoop对应的线程
    {
        return _thread_id == std::this_thread::get_id();
    }
    void Assert()
    {
        assert(std::this_thread::get_id() == _thread_id);
    }
    void RunInLoop(const Functor &cb) // 判断将要执行的任务是否处于当前线程中，如果是则执行，不是则压入队列
    {
        if (IsInLoop())
        {
            return cb();
        }
        return QueueInLoop(cb);
    }
    void QueueInLoop(const Functor &cb)
    {
        {
            std::unique_lock<std::mutex> lock(_mutex);
            _tasks.push_back(cb);
        }
        // 可能因为没有事件就绪，导致epoll阻塞，所以进行唤醒
        // 其实就是给eventfd写入一个数据，eventfd就会触发可读事件
        WakeUpEventFd();
    }
    void UpdateEvent(Channel *channel)
    {
        _poller.UpdateEvent(channel);
    }
    void RemoveEvent(Channel *channel)
    {
        _poller.RemoveEvent(channel);
    }
    void Start() // 三步走 ---> 事件监控 ， 就绪事件处理 ， 执行任务
    {
        while (1)
        {
            // 1.事件监控
            std::vector<Channel *> active;
            _poller.Poll(&active);
            // 2.就绪事件处理
            for (auto &channel : active)
            {
                channel->HandleEvent();
            }
            // 3.执行任务
            RunAllTask();
        }
    }
    void TimerAdd(uint64_t id, uint32_t delay, const TaskFunc &cb)
    {
        return _timer_wheel.Timeadd(id, delay, cb);
    }
    void TimerCancel(uint64_t id)
    {
        return _timer_wheel.TimerCancel(id);
    }
    void TimerRefresh(uint64_t id)
    {
        return _timer_wheel.TimerRefresh(id);
    }
    bool HasTimer(uint64_t id)
    {
        return _timer_wheel.HasTimer(id);
    }
};

class LoopThread
{
private:
    /*用于实现_loop获取的同步关系，避免线程创建了，但是_loop还没有实例化之前去获取_loop */
    std::mutex _mutex;
    std::condition_variable _cond;
    EventLoop *_loop;    // EventLoop指针变量，这个对象需要在线程内实例化
    std::thread _thread; // EventLoop对应的线程
private:
    /*实例化EventLoop对象，并且开始运行EventLoop模块的功能*/
    void ThreadEntry()
    {
        EventLoop loop;
        {
            std::unique_lock<std::mutex> lock(_mutex);
            _loop = &loop;
            _cond.notify_all();
        }
        _loop->Start();
    }

public:
    /*创建线程，设定线程入口函数*/
    LoopThread() : _loop(NULL), _thread(std::thread(&LoopThread::ThreadEntry, this))
    {
    }
    // 返回当前线程关联的EventLoop对象指针
    EventLoop *GetLoop()
    {
        EventLoop *loop = NULL;
        {
            std::unique_lock<std::mutex> lock(_mutex);
            _cond.wait(lock, [&]()
                       { return _loop != NULL; });
            loop = _loop;
        }
        return loop;
    }
};

class LoopThreadPool
{
private:
    int _thread_count;
    int _next_idx;
    EventLoop *_base_loop;
    std::vector<LoopThread *> _threads;
    std::vector<EventLoop *> _loops;

public:
    LoopThreadPool(EventLoop *base_loop) : _thread_count(0), _next_idx(0), _base_loop(base_loop)
    {
    }
    void SetThreadCount(int cnt)
    {
        _thread_count = cnt;
    }
    void Create()
    {
        if (_thread_count > 0)
        {
            _threads.resize(_thread_count);
            _loops.resize(_thread_count);
            for (int i = 0; i < _thread_count; i++)
            {
                _threads[i] = new LoopThread();
                _loops[i] = _threads[i]->GetLoop();
            }
        }
        return;
    }
    EventLoop *NextLoop()
    {
        if (_thread_count == 0)
        {
            return _base_loop;
        }
        _next_idx = (_next_idx + 1) % _thread_count;
        return _loops[_next_idx];
    }
};

class Any
{
    class holder
    {
    public:
        // virtual ~holder();
        virtual const std::type_info &type() = 0;
        virtual holder *clone() = 0;
    };
    template <class T>
    class placeholder : public holder
    {
    public:
        placeholder(const T val) : _val(val)
        {
        }
        virtual const std::type_info &type() // 获取子类对象保存的数据类型
        {
            return typeid(T);
        }
        virtual holder *clone() // 针对当前对象克隆出一个新的子类对象
        {
            return new placeholder(_val);
        }

    public:
        T _val;
    };
    holder *_content;

public:
    Any() : _content(NULL)
    {
    }
    template <class T>
    Any(const T &val) : _content(new placeholder<T>(val))
    {
    }
    Any(const Any &other) : _content(other._content ? other._content->clone() : nullptr)
    {
    }
    ~Any()
    {
        delete _content;
    }
    Any &swap(Any &other)
    {
        std::swap(_content, other._content);
        return *this;
    }
    template <class T>
    T *get() // 返回子类对象保存数据的指针
    {
        // 想要获取的数据的类型必须和保存的数据的类型一致
        assert(typeid(T) == _content->type());
        return &((placeholder<T> *)_content)->_val;
    }
    template <class T>
    Any &operator=(const T &val)
    {
        Any(val).swap(*this);
        return *this;
    }
    Any &operator=(const Any &other)
    {
        Any(other).swap(*this);
        return *this;
    }
};

// DISCONNECTED --连接已关闭状态 ， DISCONNECTING -- 连接待关闭状态
// CONNECTING --连接建立成功-待处理状态 ， CONNECTED -- 连接建立完成，各种设置已完成，可以通信的状态
typedef enum
{
    DISCONNECTED,
    CONNECTING,
    CONNECTED,
    DISCONNECTING
} Connstatu;
class Connection;
using PtrConnection = std::shared_ptr<Connection>;
class Connection : public std::enable_shared_from_this<Connection>
{
private:
    uint64_t _conn_id;             // 连接的唯一ID，便于连接的管理和查找----定时器ID，和_conn_id相同方便管理
    int _sockfd;                   // 连接关联的文件描述符
    bool _enable_inactive_release; // 连接是否启动非活跃销毁的判断标志，默认为false
    EventLoop *_loop;              // 连接所关联的EventLoop
    Connstatu _statu;              // 连接状态
    Socket _socket;                // 套接字操作管理
    Channel _channel;              // 连接的事件管理
    Buffer _in_buffer;             // 输入缓冲区--存放从socket中读取到的数据
    Buffer _out_buffer;            // 输出缓冲区--存放要发给对端的数据
    Any _context;                  // 请求的接受处理上下文

    using ConnectedCallback = std::function<void(const PtrConnection &)>;
    using MessageCallback = std::function<void(const PtrConnection &, Buffer *)>;
    using ClosedCallback = std::function<void(const PtrConnection &)>;
    using AnyEventCallback = std::function<void(const PtrConnection &)>;
    ConnectedCallback _connected_callback;
    MessageCallback _message_callback;
    ClosedCallback _closed_callback;
    AnyEventCallback _event_callback;
    // 组件内的连接关闭回调--组件内设置的，因为服务器组件内会把所有的连接管理起来，一旦某个连接要关闭
    // 就应该从管理的地方移出掉自己的信息
    ClosedCallback _server_closed_callback;

private:
    /*五个channel的事件回调函数*/

    // 描述符可读事件触发后调用的函数，接受socket数据到输入缓冲区中，然后调用_message_callback进行业务处理
    void HandleRead()
    {
        // 1.接收socket的数据，放到缓冲区中
        char buf[65536];
        int ret = _socket.NonBlockRecv(buf, 65535);
        if (ret < 0)
        { // 出错了，不能直接关闭连接，调用给组件使用者的关闭接口
            //DBG_LOG("没读到数据，进行关闭连接");
            return ShutdownInLoop();
        }
        // 将数据放入输入缓冲区中
        _in_buffer.WritePush(buf, ret);
        // 2.调用_message_callback进行业务处理
        if (_in_buffer.ReadAbleSize() > 0)
        { // shared_from_this 从当前对象自身获取自身的shared_ptr管理对象
            _message_callback(shared_from_this(), &_in_buffer);
        }
    }
    // 描述符可写事件触发后调用的函数，将输出缓冲区中的数据进行发送
    void HandleWrite()
    {
        //_out_buffer中保存的数据就是要发送的数据
        ssize_t ret = _socket.NonBlockSend(_out_buffer.ReadPosition(), _out_buffer.ReadAbleSize());
        if (ret < 0)
        {
            // 发送错误就该关闭连接了---实际的关闭了
            if (_in_buffer.ReadAbleSize() > 0)
            {
                _message_callback(shared_from_this(), &_in_buffer);
            }
            return Release(); // 这时候就是实际关闭了
        }
        _out_buffer.MoveReaderOffset(ret); // 不要忘了，将读偏移向后移动
        if (_out_buffer.ReadAbleSize() == 0)
        {
            _channel.DisableWrite(); // 没有数据待发送了就关闭写事件监控
            // 如果当前还是连接待关闭状态，且此时没有数据了直接释放连接
            if (_statu == DISCONNECTING)
            {
                return Release();
            }
        }
        return;
    }
    // 描述符触发挂断事件
    void HandleClose()
    {
        // 一旦连接挂断了，套接字就什么也干不了了，因此有数据待处理就处理一下，完毕后关闭连接
        if (_in_buffer.ReadAbleSize() > 0)
        {
            _message_callback(shared_from_this(), &_in_buffer);
        }
        return Release(); // 这时候就是实际关闭了
    }
    // 描述符触发出错事件
    void HandleError()
    {
        return HandleClose();
    }
    // 描述符触发任意事件：1.刷新任务的活跃度--延迟定时销毁任务；  2.调用组件使用者的任意回调函数
    void HandleEvent()
    {
        if (_enable_inactive_release == true)
        {
            _loop->TimerRefresh(_conn_id);
        }
        if (_event_callback)
            _event_callback(shared_from_this());
    }
    void EstablishedInLoop() // 连接获取之后，所处的状态下要进行各种设置(给channel设置回调函数，启动读监控)
    {
        // 1.修改连接状态 2.启动读事件监控  3.调用回调函数
        assert(_statu == CONNECTING); // 当前的状态必须一定是上层的半连接状态
        _statu = CONNECTED;           // 当前函数执行完毕，则连接进入已完成连接状态
        // 一旦启动读事件监控就有可能会立即触发读事件，如果这时候启动非活跃连接销毁
        _channel.EnableRead();
        if (_connected_callback)
            _connected_callback(shared_from_this());
    }
    void ReleaseInLoop() // 这个才是实际的释放接口
    {
        INF_LOG("使用releaseInLoop释放");
        // 1.修改连接状态
        _statu = DISCONNECTED;
        // 2.移出连接的事件监控
        _channel.Remove();
        // 3.关闭描述符
        _socket.Close();
        // 4.如果当前定时器队列中还有定时销毁任务，则取消任务
        if (_loop->HasTimer(_conn_id))
            CancelInactiveReleaseInLoop();
        INF_LOG("使用releaseInLoop释放");
        // 5.调用关闭回调函数，避免先移出服务器管理的信息导致Connection被释放，再去处理会出错，因此先调用用户的回调函数
        if (_closed_callback)
            _closed_callback(shared_from_this());
        // 移出服务器内部管理的信息
        if (_server_closed_callback)
            INF_LOG("使用server_closed_callback");
            _server_closed_callback(shared_from_this());
        
    }
    
    // 这个接口并不是实际的发送接口，而只是把数据放到缓冲区中，启动了可写事件
    void SendInLoop(const char *data, size_t len)
    {
        if (_statu == DISCONNECTED)
        {
            return;
        }
        _out_buffer.WritePush(data, len);
        if (_channel.WriteAble() == false)
        {
            _channel.EnableWrite();
        }
    }
    // 这个关闭操作并非实际的连接释放操作，还需要判断有没有数据待处理，待发送
    void ShutdownInLoop()
    {
        _statu = DISCONNECTING; // 设置连接为半关闭状态
        if (_in_buffer.ReadAbleSize() > 0)
        {
            if (_message_callback)
                _message_callback(shared_from_this(), &_in_buffer);
        }
        // 要么就是写入数据的时候出错关闭，要么就是数据已经发送完了关闭。
        if (_out_buffer.ReadAbleSize() > 0)
        {
            if (_channel.WriteAble() == false)
            {
                _channel.EnableWrite();
            }
        }
        // 没有需要发送的数据直接关闭
        if (_out_buffer.ReadAbleSize() == 0)
        {
            Release();
        }
    }
    // 启动非活跃连接释放规则
    void EnableInactiveReleaseInLoop(int sec)
    {
        _enable_inactive_release = true;
        // 如果存在则刷新延迟一下
        if (_loop->HasTimer(_conn_id))
        {
            return _loop->TimerRefresh(_conn_id);
        }
        return _loop->TimerAdd(_conn_id, sec, std::bind(&Connection::Release, this));
    }
    // 取消非活跃连接释放规则
    void CancelInactiveReleaseInLoop()
    {
        _enable_inactive_release = false;
        if (_loop->HasTimer(_conn_id))
        {
            _loop->TimerCancel(_conn_id);
        }
    }
    // 协议切换---重置上下文以及阶段性回调处理函数--并未这个接口必须在EventLoop线程中立即执行
    // 防备新的事件触发后，处理的时候，切换任务还没有被执行，会导致数据使用原协议处理了
    void UpgradeInLoop(const Any &context, const ConnectedCallback &conn, const MessageCallback &msg, const ClosedCallback &closed, const AnyEventCallback &event)
    {
        _context = context;
        _connected_callback = conn;
        _message_callback = msg;
        _closed_callback = closed;
        _event_callback = event;
    }

public:
    Connection(EventLoop *loop, uint64_t conn_id, int sockfd) : _conn_id(conn_id), _sockfd(sockfd), _enable_inactive_release(false),
                                                                _loop(loop), _statu(CONNECTING), _socket(_sockfd), _channel(sockfd, loop)
    {
        _channel.SetCloseCallback(std::bind(&Connection::HandleClose, this));
        _channel.SetErrorCallback(std::bind(&Connection::HandleError, this));
        _channel.SetReadCallback(std::bind(&Connection::HandleRead, this));
        _channel.SetWriteCallback(std::bind(&Connection::HandleWrite, this));
        _channel.SetEventCallback(std::bind(&Connection::HandleEvent, this));
    }
    ~Connection()
    {
        DBG_LOG("RELEASE CONNECTION:%p", this);
    }
    int Fd() { return _sockfd; }  // 获取管理的文件描述符
    int Id() { return _conn_id; } // 获取连接ID
    void Established()            // 连接建立就绪后，进行channel回调设置，启动读监控，调用_conn_callback
    {
        _loop->RunInLoop(std::bind(&Connection::EstablishedInLoop, this));
    }
    void Send(const char *data, size_t len) // 发送数据，将数据放到发送缓冲区，启动写事件监控
    {
        _loop->RunInLoop(std::bind(&Connection::SendInLoop, this, data, len));
    }
    void Shutdown() // 提供给组件使用者的关闭接口--并不实际关闭，需要判断有没有数据待处理
    {
        _loop->RunInLoop(std::bind(&Connection::ShutdownInLoop, this));
    }
    void Release()
    {
        _loop->QueueInLoop(std::bind(&Connection::ReleaseInLoop , this));
    }
    void EnableInactiveRelease(int sec) // 启动非活跃销毁，并定义多长时间无通信就是非活跃，添加定时任务
    {
        _loop->RunInLoop(std::bind(&Connection::EnableInactiveReleaseInLoop, this, sec));
    }
    void CancelInactiveRelease() // 取消非活跃销毁
    {
        _loop->RunInLoop(std::bind(&Connection::CancelInactiveReleaseInLoop, this));
    }
    void SetContext(const Any &context) // 设置上下文--连接建立完成时进行调用
    {
        _context = context;
    }
    Any *GetContext() // 获取上下文，返回的是指针
    {
        return &_context;
    }
    void SetConnectedCallback(const ConnectedCallback &cb)
    {
        _connected_callback = cb;
    }
    void SetMessageCallback(const MessageCallback &cb)
    {
        _message_callback = cb;
    }
    void SetClosedCallback(const ClosedCallback &cb)
    {
        _closed_callback = cb;
    }
    void SetAnyEventCallback(const AnyEventCallback &cb)
    {
        _event_callback = cb;
    }
    void SetSvrClosedCallback(const ClosedCallback &cb)
    {
        _server_closed_callback = cb;
    }
    // 切换协议--重置上下文以及阶段性处理函数
    void Upgrade(const Any &context, const ConnectedCallback &conn, const MessageCallback &msg, const ClosedCallback &closed, const AnyEventCallback &event)
    {
        _loop->Assert();
        _loop->RunInLoop(std::bind(&Connection::UpgradeInLoop, this, context, conn, msg, closed, event));
    }
};

class Acceptor
{
private:
    Socket _socket;   // 用于创建监听套接字
    EventLoop *_loop; // 用于对监听套接字进行事件监控
    Channel _channel; // 用于对监听套接字进行事件管理
    using AcceptCallback = std::function<void(int)>;
    AcceptCallback _accept_callback;

private:
    // 监听套接字的读事件回调处理函数---获取新链接，调用_accept_callback函数进行回调处理；
    void HandleRead()
    {
        int newfd = _socket.Accept();
        if (newfd < 0)
        {
            return;
        }
        if (_accept_callback)
            _accept_callback(newfd);
    }
    int CreateServer(int port)
    {
        bool ret = _socket.CreateServer(port);
        assert(ret == true);
        return _socket.Fd();
    }

public:
    Acceptor(EventLoop *loop, int port) : _loop(loop), _socket(CreateServer(port)), _channel(_socket.Fd(), loop)
    {
        _channel.SetReadCallback(std::bind(&Acceptor::HandleRead, this));
    }
    void SetAcceptCallback(const AcceptCallback &cb)
    {
        _accept_callback = cb;
    }
    void Listen()
    {
        _channel.EnableRead();
    }
};

class TcpServer
{
private:
    uint64_t _conn_id; // 这是一个自动增长的连接ID
    int _timeout;      // 这是非活跃连接的统计时间--多长时间无通信就是非活跃连接
    int _port;
    bool _enable_inactive_release;                      // 是否启动了非活跃连接超时销毁的判读标志
    EventLoop _base_loop;                               // 这是主线程的EventLoop对象，负责监听事件的处理
    Acceptor _acceptor;                                 // 这是监听套接字的管理对象
    LoopThreadPool _pool;                               // 这是从属EventLoop线程池
    std::unordered_map<uint64_t, PtrConnection> _conns; // 保存管理所有连接对应的shared_ptr对象

    using ConnectionCallback = std::function<void(const PtrConnection &)>;
    using MessageCallback = std::function<void(const PtrConnection &, Buffer *)>;
    using ClosedCallback = std::function<void(const PtrConnection &)>;
    using AnyEventCallback = std::function<void(const PtrConnection &)>;
    ConnectionCallback _connected_callback;
    MessageCallback _message_callback;
    ClosedCallback _closed_callback;
    AnyEventCallback _event_callback;

private:
    void NewConnection(int fd)
    {
        _conn_id++;

        PtrConnection conn(new Connection(_pool.NextLoop(), _conn_id, fd));
        conn->SetMessageCallback(_message_callback);
        conn->SetClosedCallback(_closed_callback);
        conn->SetConnectedCallback(_connected_callback);
        conn->SetAnyEventCallback(_event_callback);
        conn->SetSvrClosedCallback(std::bind(&TcpServer::RemoveConnection, this, std::placeholders::_1));
        if (_enable_inactive_release)
            conn->EnableInactiveRelease(_timeout); // 启动非活跃超时销毁
        conn->Established();
        _conns.insert({_conn_id, conn});
        DBG_LOG("添加一个新的连接");
    }
    void RemoveConnectionInLoop(PtrConnection conn)
    {
        int id = conn->Id();
        auto it = _conns.find(id);
        if (it != _conns.end())
        {
            _conns.erase(it);
        }
    }
    void RemoveConnection(PtrConnection conn)
    {
        _base_loop.RunInLoop(std::bind(&TcpServer::RemoveConnectionInLoop, this, conn));
    }
    void RunAfterInLoop(const TaskFunc &task, int delay)
    {
        _conn_id++;
        _base_loop.TimerAdd(_conn_id, delay, task);
    }

public:
    TcpServer(int port) : _port(port), _enable_inactive_release(false),
                          _conn_id(0), _acceptor(&_base_loop, port), _pool(&_base_loop)
    {
        _acceptor.SetAcceptCallback(std::bind(&TcpServer::NewConnection, this, std::placeholders::_1));
        _acceptor.Listen(); // 将监听套接字挂到baseloop上开始监控
    }
    void SetThreadCount(int cnt)
    {
        _pool.SetThreadCount(cnt);
    }
    void SetConnectionCallback(const ConnectionCallback &cb) { _connected_callback = cb; }
    void SetMessageCallback(const MessageCallback &cb) { _message_callback = cb; }
    void SetClosedCallback(const ClosedCallback &cb) { _closed_callback = cb; }
    void SetAnyEventCallback(const AnyEventCallback &cb) { _event_callback = cb; }
    void EnableInactiveRelease(int timeout)
    {
        _timeout = timeout;
        _enable_inactive_release = true;
    }
    // 添加一个定时任务
    void RunAfter(const TaskFunc &task, int delay)
    {
        _base_loop.RunInLoop(std::bind(&TcpServer::RunAfterInLoop, this, task, delay));
    }
    void Start()
    {
        _pool.Create(); // 创建线程池中的从属线程
        _base_loop.Start();
    }
};

void TimeWheel::Timeadd(uint64_t &id, uint32_t &delay, const TaskFunc &cb)
{
    _loop->RunInLoop(std::bind(&TimeWheel::TimeaddInLoop, this, id, delay, cb));
}
void TimeWheel::TimerCancel(uint64_t id)
{
    _loop->RunInLoop(std::bind(&TimeWheel::TimerCancelInLoop, this, id));
}
void TimeWheel::TimerRefresh(uint64_t id)
{
    _loop->RunInLoop(std::bind(&TimeWheel::TimerRefreshInLoop, this, id));
}
void Channel::Update()
{
    _loop->UpdateEvent(this);
}

void Channel::Remove()
{
    _loop->RemoveEvent(this);
}
class NetWork
{
public:
    NetWork()
    {
        DBG_LOG("SIG INIT");
        signal(SIGPIPE, SIG_IGN);
    }
};
static NetWork net;