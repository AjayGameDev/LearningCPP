#include <functional>
#include <iostream>
#include <queue>
#include <thread>
#include <vector>
#include <syncstream>
#include "Timer.h"


class Threadpool
{
    enum State : int {Sleeping,Working,Exiting};
    std::atomic<int> state = Sleeping;
    std::vector<std::jthread> threads;

    void WaitOrWork()
    {
        while (state!=Exiting)
        {
            state.wait(Sleeping); // if state is sleeping then wait until value changes so it doesn't run cpu and 100% checking empty while loop

            if (state==Working)
            {
                volatile uint64_t sum = 0;
                for (int64_t i = 0; i < INT64_MAX-1; ++i)
                {
                    sum += i;
                }
                std::osyncstream(std::cout) << "Thread ID : " << std::this_thread::get_id() << "\n" << sum;
            }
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

    void Wakeup()
    {
        state = Working;
        state.notify_all();
    }

    void GoToSleep()
    {
        state = Sleeping;
    }

    ~Threadpool()
    {
        state = Exiting;
        state.notify_all();
    }

};


void task_sleep(int duration)
{
    std::this_thread::sleep_for(std::chrono::seconds(duration));
    std::osyncstream(std::cout) << "Thread ID : " << std::this_thread::get_id() << "\n";
}

uint32_t task_add(uint32_t upto)
{
    uint32_t sum = 0;
    for (int i = 0; i < upto; ++i)
    {
        sum += i;
    }

    return sum;
}

int main()
{

    Timer timer;
    timer.startTimer();

    const uint32_t threadCount = std::thread::hardware_concurrency();
    Threadpool threadpool(threadCount);


    std::queue<std::function<void()>> taskQueue;
    taskQueue.emplace([]() { task_sleep(1); }); // creates std::function from lambda, push would have created temp variable std::function instead
    uint32_t sum = 0;
    taskQueue.emplace([&sum]() { task_add(1000000); });



    std::cout << "Thread count: " << threadCount << "\n"; // total threads includes this one
    std::cout << "Main thread ID: " << std::this_thread::get_id() << "\n"; // main thread id

    timer.endTimer();


    threadpool.Wakeup();

    std::this_thread::sleep_for(std::chrono::minutes(3));

    return 0;
}