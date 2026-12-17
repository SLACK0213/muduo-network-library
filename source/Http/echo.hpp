#include "server.hpp"

class EchoServer
{
private:
    TcpServer _server;
private:
    void OnClosed(const PtrConnection &conn)
    {
        DBG_LOG("CLOSE CONNECTION:%p", conn.get());
    }
    void OnMessage(PtrConnection conn, Buffer *buf)
    {
        //DBG_LOG("%s", buf->ReadPosition());
        buf->MoveReaderOffset(buf->ReadAbleSize());
        std::string str = "Hello , world";
        conn->Send(str.c_str(), str.size());
        //conn->Shutdown();
    }

    void OnConnected(PtrConnection conn)
    {
        DBG_LOG("NEW CONNECTION: %p", conn.get());
    }
public:
    EchoServer(int port):_server(port)
    {   
        _server.SetThreadCount(6);

        /****重大bug***----在我们启动非活跃连接定时销毁的时候，本质是将这个连接销毁函数添加到了定时任务队列中去，
        但是时间到了我们执行定时任务的机制是将它放在一个vecotr中其中管理我们的这个任务，时间到了shared_ptr计数会将TimerTask释放，
        调用TimerTask的析构函数（分两部分，1.任务执行函数，2.在时间轮中取消对任务的管理），
        此时在调用1.执行函数时--也就是我们的销毁连接函数，矛盾的点来了，
        在销毁连接函数中我们会检查一下定时任务队列--时间轮（也就是2.要取消管理的那个队列）中还有没有定时任务，
        有的话给它进行取消，重点来了--因为我们管理的weak_ptr指针还存在，因为我们此时还没有执行到第二步所以会进行取消任务，
        但是由于我们的任务对象实际已经在执行任务队列中被释放了（shared_ptr计数为0了），此时会导致weak_ptr转为shared_ptr进行调用时发生野指针操作从而系统段结束错误*/

        //解决方法：在删除任务接口中，将weak_ptr转化为shared_ptr，然后判断一下是否存在，不存在则直接退出，这样就不会发生段错误
        _server.EnableInactiveRelease(3);
        _server.SetClosedCallback(std::bind(&EchoServer::OnClosed , this , std::placeholders::_1));
        _server.SetConnectionCallback(std::bind(&EchoServer::OnConnected , this , std::placeholders::_1));
        _server.SetMessageCallback(std::bind(&EchoServer::OnMessage , this , std::placeholders::_1 , std::placeholders::_2));
    }
    void Start()
    {
        _server.Start();
    }
};