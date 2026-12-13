#include <iostream>
#include "Timer.h"
#include "Threadpool.h"
#include "Maths.h"







int main()
{

    Timer timer;

    uint32_t threadCount = std::thread::hardware_concurrency();
    Threadpool threadpool((threadCount) - 1); // main thread will participate too

    threadpool.Wait();

    return 0;
}

