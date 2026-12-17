#include<regex>
#include<string>
#include<iostream>

int main()
{
    std::string str = "GET /bitejiuyeke?a=b&c=d HTTP/1.1\r\n";
    std::regex e("(GET|HEAD|POST) ([^?]+)(?:\\?(.*))? (HTTP/1\\.[01])(?:\n|\r\n)?");
    std::smatch match;

    bool ret = std::regex_match(str , match , e);
    for(auto&i : match)
    {
        std::cout << i << std::endl;
    }

}