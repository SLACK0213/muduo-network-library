#include"../source/server.hpp"
#include<iostream>

int main()
{
    Socket sock_cli;
    int ret = sock_cli.CreateClient("127.0.0.1" , 8080);
    DBG_LOG("套接字Fd: %d" , sock_cli.Fd());
    if(ret < 0)
    {
        std::cout << "连接失败" <<std::endl;
    }
    else std::cout << "连接成功" <<std::endl;
    std::string req = "GET /hello HTTP/1.1\r\nConnection: keep-alive\r\nContent-Length: 100\r\n\r\nbitjie";
    //DBG_LOG("%s" , req.c_str());
    while(1)
    {
        assert(sock_cli.Send(req.c_str() , req.size()) != -1);
        assert(sock_cli.Send(req.c_str() , req.size()) != -1);
        assert(sock_cli.Send(req.c_str() , req.size()) != -1);
        assert(sock_cli.Send(req.c_str() , req.size()) != -1);
        assert(sock_cli.Send(req.c_str() , req.size()) != -1);
        assert(sock_cli.Send(req.c_str() , req.size()) != -1);
        assert(sock_cli.Send(req.c_str() , req.size()) != -1);
        assert(sock_cli.Send(req.c_str() , req.size()) != -1);
        char buf[1024];
        assert(sock_cli.Recv(buf , sizeof(buf)-1) > 0);
        DBG_LOG("[%s]" , buf);
        sleep(3);
    }
    sock_cli.Close();
}