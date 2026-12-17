#include<unistd.h>
#include<utility>
#include<typeinfo>
#include<iostream>
#include<cassert>
#include<any>
class Any
{
    class holder
    {
    public:
        //virtual ~holder();
        virtual const std::type_info& type() = 0;
        virtual holder *clone() = 0;
    };
    template<class T>
    class placeholder : public holder
    {
    public:
        placeholder(const T val):_val(val)
        {
        }
        virtual const std::type_info& type()//获取子类对象保存的数据类型
        {
            return typeid(T);
        }
        virtual holder *clone()//针对当前对象克隆出一个新的子类对象
        {
            return new placeholder(_val);
        }
    public:
        T _val;
    };
    holder *_content;
public:
    Any():_content(NULL)
    {}
    template<class T>
    Any(const T &val):_content(new placeholder<T>(val))
    {
    }
    Any(const Any &other):_content(other._content ? other._content->clone() : nullptr)
    {
    }
    ~Any()
    {
        delete _content;
    }
    Any& swap(Any &other)
    {
        std::swap(_content , other._content);
        return *this;
    }
    template<class T>
    T* get()//返回子类对象保存数据的指针
    {
        //想要获取的数据的类型必须和保存的数据的类型一致
        assert(typeid(T) == _content->type());
        return &((placeholder<T>*)_content)->_val;
    }
    template<class T>
    Any& operator=(const T &val)
    {
        Any(val).swap(*this);
        return *this;
    }
    Any& operator=(const Any &other)
    {
        Any(other).swap(*this);
        return *this;
    }
};
class Test
{
public:
    Test(){
        std::cout << "构造" <<std::endl;
    }
    ~Test()
    {
        std::cout << "析构" <<std::endl;
    }
};
int main()
{
    //自定义any使用
    /*Any a;
    a = 10;
    int *t = a.get<int>();
    std::cout << *t << std::endl;
    a = std::string("abdcsf");
    std::string *s = a.get<std::string>();
    std::cout << *s << std::endl;*/
    
    //c++17中的any库
    std::any a;
    a = 10;
    std::cout << std::any_cast<int>(a) << std::endl;
    int *p = std::any_cast<int>(&a);
    std::cout << *p << std::endl;
    return 0;
}