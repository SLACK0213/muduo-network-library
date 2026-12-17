
#include<iostream>
#include<vector>



int main()
{
    //EchoServer server(8080);
    //server.Start();    
}


// LoopThreadPool *loop_pool;
// EventLoop base_loop;
// uint64_t conn_id = rand() % 1S00;
//std::unordered_map<uint64_t , PtrConnection> _conn;


// void Accept(int fd)
// {
//     //std::cout << "连接来了" << std::endl;
//     conn_id++;
    
//     PtrConnection conn(new Connection(loop_pool->NextLoop() , conn_id , fd));
//     conn->SetMessageCallback(std::bind(OnMessage , std::placeholders::_1 , std::placeholders::_2));
//     conn->SetSvrClosedCallback(std::bind(ConnectionDestroy , std::placeholders::_1));
//     conn->SetConnectedCallback(std::bind(OnConnected , std::placeholders::_1));
//     conn->Established();
//     _conn.insert({conn_id , conn});
//     DBG_LOG("NEW-------------");
// }
// srand(time(NULL));
    // loop_pool = new LoopThreadPool(&base_loop);
    // loop_pool->SetThreadCount(2);
    // loop_pool->Create();
    // Acceptor acceptor(&base_loop , 8080);
    // acceptor.SetAcceptCallback(std::bind(Accept , std::placeholders::_1));
    // acceptor.Listen();
    // base_loop.Start();
    // sock_cli.Send(buf , ret);
    // sock_cli.Close();
    // sock_svr.Close();

