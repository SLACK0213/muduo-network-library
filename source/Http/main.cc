#include<iostream>
#include"http.hpp"
#define WWWROOT "./wwwroot/"
std::string Request(const HttpRequest &req)
{
    std::stringstream ss;
    ss << req._method << " " << req._path << " " << req._version << "\r\n";
    for(auto &it : req._params)
    {
        ss << it.first << " " << it.second << "\r\n";
        DBG_LOG("%s-%s" , it.first.c_str() , it.second.c_str());
    }
    for(auto &it : req._headers)
    {
        ss << it.first << " " << it.second << "\r\n";
    }
    ss << "\r\n"; 
    ss << req._body;
    return ss.str();
}
void Hello(const HttpRequest &req , HttpResponse *resp)
{
    resp->SetContent(Request(req) , "text/plain");
}
void Login(const HttpRequest &req , HttpResponse *resp)
{
    resp->SetContent(Request(req) , "text/plain");
}
void PutFile(const HttpRequest &req , HttpResponse *resp)
{
    resp->SetContent(Request(req) , "text/plain");
}
void DelFile(const HttpRequest &req , HttpResponse *resp)
{
    resp->SetContent(Request(req) , "text/plain");
}
int main()
{
    HttpServer server(8080);
    server.SetThreadCount(3);
    server.SetBaseDir(WWWROOT);
    server.Get("/hello" , Hello);
    server.Post("/login" , Login);
    server.Put("/1234.txt" , PutFile);
    server.Delete("/1234.txt" , DelFile);
    server.Listen();
    return 0;
}