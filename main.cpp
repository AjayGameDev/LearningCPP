#include <iostream>
#include <thread>

uint32_t Add(uint32_t range,uint32_t& sum)
{
    sum = 0;

    for (int i = 1; i <= range; ++i)
    {
        sum += i;
    }

    return sum;
    //std::cout << sum << "\n";
}

int main()
{

    uint32_t sum = 0;
    std::thread thread_sum(Add,10,std::ref(sum));

    const uint32_t threadCount = std::thread::hardware_concurrency();

    std::cout << "Thread count: " << threadCount << "\n"; // total threads includes this one
    std::cout << "Sum thread ID: " << thread_sum.get_id() << "\n";
    std::cout << "Main thread ID: " << std::this_thread::get_id() << "\n"; // main thread id

    thread_sum.join(); // wait on main thread until thread_sum completes
    std::cout << sum << "\n";

    return 0;
}