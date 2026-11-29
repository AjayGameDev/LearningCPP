#include <iostream>
#include <thread>
#include <vector>
#include <syncstream>
#include "Timer.h"

void task(int duration)
{
    std::this_thread::sleep_for(std::chrono::seconds(duration));
    std::osyncstream(std::cout) << "Thread ID : " << std::this_thread::get_id() << "\n";
}

int main()
{

    Timer timer;
    timer.startTimer();

    const uint32_t threadCount = std::thread::hardware_concurrency();
    std::vector<std::thread> threadPool;

    threadPool.reserve(threadCount);

    for (int i = 0; i < threadCount; ++i)
    {
        std::thread thread(task,i);
        threadPool.push_back(std::move(thread));
    }

    std::cout << "Thread count: " << threadCount << "\n"; // total threads includes this one
    std::cout << "Main thread ID: " << std::this_thread::get_id() << "\n"; // main thread id

    timer.endTimer();
    for (int i = 0; i < threadCount; ++i)
    {
        threadPool[i].join();
    }




    return 0;
}