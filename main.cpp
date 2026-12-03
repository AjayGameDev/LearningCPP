#include <functional>
#include <iostream>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>
#include <syncstream>
#include "Timer.h"


class Threadpool
{
    std::atomic<bool> Exiting {false};
    std::vector<std::jthread> threads;

    std::queue<std::move_only_function<void()>> taskQueue; //  std::function<ReturnType(parameters)> variableName;     Example:  std::function<void(int,float)> cullingFunctions;
    std::mutex queueMutex;
    std::atomic<uint32_t> taskCount{0};
    std::atomic<uint32_t> unfinishedTasks{0};


    void WaitOrWork()
    {

        while (true)
        {
            if (Exiting)
                return;


            taskCount.wait(0);
            if (Exiting)
                return;

            RunTask();

        }
    }

public:

    explicit Threadpool(const uint32_t threadCount)
    {
        threads.reserve(threadCount);
        for (int i = 0; i < threadCount; ++i)
        {
            threads.emplace_back([this](){WaitOrWork();});
        }
    }

    bool IsWorking()
    {
        if (unfinishedTasks.load() > 0)
            return true;
        else
            return false;
    }

    void Enqueue(std::move_only_function<void()> function)
    {
        std::lock_guard lock(queueMutex);
        taskQueue.emplace(std::move(function));
        unfinishedTasks.fetch_add(1);
        taskCount.fetch_add(1);
        taskCount.notify_one();
    }

    void Wait()
    {
        while (IsWorking())
        {
            //std::this_thread::yield(); // main thread is just waiting, sitting idle until work finishes
            if (!RunTask())
                std::this_thread::yield(); // now main thread is participating too [it will grab tasks but wait if it's done,queue is empty but other threads are still finishing their tasks]
        }

    }

    bool RunTask()
    {
        std::move_only_function<void()> task;

        {
            std::lock_guard lock(queueMutex);    // it will be unlocked after getting out of scope
            if (!taskQueue.empty())
            {
                task = std::move(taskQueue.front());
                taskQueue.pop();

                taskCount.fetch_sub(1);
            }

        }

        if (task)
        {
            task();
            unfinishedTasks.fetch_sub(1);
            return true;
        }

        return false;
    }

    ~Threadpool()
    {
        Exiting = true;
        taskCount.store(1); // threads are waiting on the taskCount so set it 1 to wake them up so they can exit
        taskCount.notify_all();
    }

};




void task_sleep(int duration)
{
    std::this_thread::sleep_for(std::chrono::seconds(duration));
    std::osyncstream(std::cout) << "Thread ID : " << std::this_thread::get_id() << "\n";
}

void task_add(uint32_t upto)
{
    uint32_t sum = 0;
    for (uint32_t i = 0; i < upto; ++i)
    {
        sum += i * 3 + (i ^ 0x5555);
    }

    volatile int32_t sum2 = sum;
    //return sum;
}

int main()
{

    Timer timer;

    const uint32_t threadCount = std::thread::hardware_concurrency();
    Threadpool threadpool(threadCount - 1); // main thread will participate too

    std::cout << "Thread count: " << threadCount << "\n"; // total threads includes this one
    std::cout << "Main thread ID: " << std::this_thread::get_id() << "\n"; // main thread id


    timer.startTimer();

    for (int i = 0; i < 16; ++i)
    {
        task_add(UINT32_MAX);
    }

    timer.endTimer();


    timer.startTimer();

    for (int i = 0; i < 16; ++i)
    {
        threadpool.Enqueue([]() { task_add(UINT32_MAX); }); // using lambda instead of push to avoid temp variable creation
    }


    threadpool.Wait();


    timer.endTimer();


    return 0;
}
