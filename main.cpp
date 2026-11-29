#include <functional>
#include <iostream>
#include <queue>
#include <thread>
#include <vector>
#include <syncstream>
#include "Timer.h"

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
    std::vector<std::jthread> threadPool;
    threadPool.reserve(threadCount);

    std::queue<std::function<void()>> taskQueue;
    taskQueue.emplace([]() { task_sleep(1); }); // creates std::function from lambda, push would have created temp variable std::function instead
    uint32_t sum = 0;
    taskQueue.emplace([&sum]() { task_add(1000000); });

    for (int i = 0; i < threadCount; ++i)
    {
        std::jthread thread(task_sleep,i);
        threadPool.push_back(std::move(thread));
    }

    std::cout << "Thread count: " << threadCount << "\n"; // total threads includes this one
    std::cout << "Main thread ID: " << std::this_thread::get_id() << "\n"; // main thread id

    timer.endTimer();




    return 0;
}