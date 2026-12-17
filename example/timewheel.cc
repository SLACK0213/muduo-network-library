#include<iostream>
#include <functional>
#include<cstdint>
#include<memory>
#include<vector>
#include<unistd.h>
#include<unordered_map>
using TaskFunc = std::function<void()>;
using ReleaseFunc = std::function<void()>;
class TimerTask
{
private:
    uint64_t _id;       //定时器任务对象id
    uint32_t _timeout;  //定时任务的超时时间
    TaskFunc _task_cb;
    ReleaseFunc _release;
    bool _canel;
public:
    TimerTask(uint64_t id , uint32_t delay , const TaskFunc &cb):_id(id) , _timeout(delay) , _task_cb(cb),_canel(false)
    {

    }
    ~TimerTask()
    {
        _task_cb();
        _release();
    }
    void SetCanel()
    {
        _canel = true;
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
    int _tick;      //当前的秒针 ， 走到哪里释放哪里，  释放哪里就相当于执行哪里的任务。
    int _capacity; //表盘最大数量---也就是最大延迟时间
    std::unordered_map<uint64_t , WeakTask> _timer;
private:
    void RemoveTimer(uint64_t id)
    {  
        auto it = _timer.find(id);
        if(it != _timer.end())
        {
            _timer.erase(it);
        }
    }
public:
    TimeWheel():_capacity(60) , _tick(0) , _wheel(60)
    {

    }
    void Timeadd(uint64_t id , uint32_t delay , const TaskFunc &cb) //添加定时任务
    {
        PtrTask pt(new TimerTask(id , delay , cb));
        pt->SetRelease(std::bind(&TimeWheel::RemoveTimer , this , id));
        int pos = (_tick + delay) % _capacity;
        _wheel[pos].push_back(pt);
        _timer[id] = WeakTask(pt);
    }
    void TimerCanel(uint64_t id)
    {
        //通过保存的定时器对象的weak_ptr构造一个shared_ptr出来，添加到轮子中
        auto it = _timer.find(id);
        if(it == _timer.end())
        {
            return; //没找到定时任务，无法刷新、延迟
        }
        PtrTask pt = it->second.lock();
        pt->SetCanel();
    }
    void TimerRefresh(uint64_t id) //刷新/延迟定时任务
    {
        //通过保存的定时器对象的weak_ptr构造一个shared_ptr出来，添加到轮子中
        auto it = _timer.find(id);
        if(it == _timer.end())
        {
            return; //没找到定时任务，无法刷新、延迟
        }
        PtrTask pt = it->second.lock(); //lock获取weak_ptr管理的对象对应的shared_ptr;
        int pos = (_tick + pt->DelayTime()) % _capacity;
        
        _wheel[pos].push_back(pt);
    }
    //这个函数应该每秒钟被执行一次，相当于秒针向后走一格
    void RunTimerTask()
    {
        _tick = (_tick + 1) % _capacity;
        //std::cout << _tick << std::endl;
        _wheel[_tick].clear(); //清空指定位置的数组，就会把当前数组中保存的所有管理定时对象的shared_ptr释放掉。 
    }
};


class Test
{
public:
    Test()
    {
        std::cout << "构造" << std::endl;
    }
    ~Test()
    {
        std::cout << "析构" << std::endl;
    }
};
void Delete(Test *t)
{
    delete t;
}

int main()
{
    TimeWheel tw;
    Test *t = new Test();
    tw.Timeadd(888 , 5 , std::bind(Delete , t));
    for(int i = 0 ; i < 5 ; i ++)
    {
        sleep(1);
        tw.RunTimerTask();
        tw.TimerRefresh(888);
    }
    while(1)
    {
        sleep(1);
        tw.RunTimerTask();
        std::cout << "-----------\n";
    }
}