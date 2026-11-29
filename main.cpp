#include <assert.h>
#include <cstdint>
#include <iostream>
#include <vector>

class MemoryAllocator : public std::pmr::memory_resource
{
    size_t size; // in bytes
    size_t freeSpace;
    size_t offset;
    std::byte* memory; // C++ doesn't allow arithmetic on *void or void pointer so memory + offset won't work

public:

    explicit MemoryAllocator(const int64_t requestedSize) : size(requestedSize),offset(0)
    {
        if (requestedSize <= 0)
        {
            throw std::invalid_argument("Required size must be positive");
        }

        memory = static_cast<std::byte*>(std::malloc(size));

        if (memory==nullptr)
        {
            throw std::runtime_error("Not enough memory allocated by OS");
        }

        offset = 0;
        freeSpace = requestedSize;
    }
    ~MemoryAllocator() override // because pmr base class virtual destructor
    {
        std::free(memory);
    }

    template<typename T>
    T* Allocate(const size_t count)
    {
        if (count > SIZE_MAX/sizeof(T))
            return nullptr;

        size_t alignment = alignof(T);
        size_t requestedSize = count * sizeof(T);


        return static_cast<T*>(AllocateBytes(requestedSize,alignment));
    }

    /*
    std::byte* Allocate(const size_t requestedSize,const size_t alignment = alignof(std::max_align_t))
    {


        // Convert current position address into integer so we know we are starting at aligned address
        // static cast can't convert from pointer to value(int,float)[Except bool] or pointer(int* or float*) to another pointer(byte* or int* or float*) types so use reinterpret cast which will just tell compiler that see it as just a number and not pointer
        // static cast can be used for void* here for all types but that doesn't allow pointer arithmetic like memory + offset + padding
        uintptr_t currentAddress = reinterpret_cast<uintptr_t>(memory) + offset;

        uintptr_t alignedAddress = 0;

        if ( (alignment & (alignment - 1) ) == 0) // if alignment is power of 2(1,2,4,8)
             alignedAddress = (currentAddress + alignment - 1) & ~(alignment - 1);
        else
            alignedAddress = ( (currentAddress + alignment - 1) / alignment ) * alignment;


        size_t padding = alignedAddress - currentAddress;

        if ( padding > freeSpace || requestedSize  > (freeSpace - padding) )
            return nullptr;

        std::byte* address = memory + offset + padding;

        offset = offset + padding + requestedSize;
        freeSpace = size - offset;

        return address;
    }

    */

    void* AllocateBytes(size_t requestedSize,size_t alignment = alignof(max_align_t))
    {
        // Convert current position address into integer so we know we are starting at aligned address
        // static cast can't convert from pointer to value(int,float)[Except bool] or pointer(int* or float*) to another pointer(byte* or int* or float*) types so use reinterpret cast which will just tell compiler that see it as just a number and not pointer
        // static cast can be used for void* here for all types but that doesn't allow pointer arithmetic like memory + offset + padding
        uintptr_t currentAddress = reinterpret_cast<uintptr_t>(memory) + offset;

        uintptr_t alignedAddress = 0;

        if ( (alignment & (alignment - 1) ) == 0) // if alignment is power of 2(1,2,4,8)
            alignedAddress = (currentAddress + alignment - 1) & ~(alignment - 1);
        else
            alignedAddress = ( (currentAddress + alignment - 1) / alignment ) * alignment;


        size_t padding = alignedAddress - currentAddress;

        if ( padding > freeSpace || requestedSize  > (freeSpace - padding) )
            return nullptr;

        std::byte* address = memory + offset + padding;

        offset = offset + padding + requestedSize;
        freeSpace = size - offset;

        return address;
    }

    void Reset()
    {
        offset = 0;
        freeSpace = size;
    }

    // delete copy constructors to avoid double free crash
    MemoryAllocator(const MemoryAllocator&) = delete;
    MemoryAllocator& operator=(const MemoryAllocator&) = delete;



protected:



    void* do_allocate(size_t bytes, size_t alignment) override  // called automatically when std::pmr::vector needs memory
    {
        void* pointer = AllocateBytes(bytes,alignment);
        if (pointer == nullptr)
        {
            throw std::bad_alloc();
        }

        return pointer;
    }

    void do_deallocate(void* p,size_t bytes,size_t alignment) override
    {
        // called automatically when std::pmr::vector wants to free memory but in case of arena it shouldn't do anything
    }

    [[nodiscard]] bool do_is_equal(const memory_resource &other) const noexcept override
    {
        return (this == &other);
    }







};

int main()
{
    MemoryAllocator memoryAllocator(1024LL * 1024LL * 1024LL); // Create memory pool of 1GB
    int count = 10;
    int* intArray = memoryAllocator.Allocate<int>(count);

    if (intArray!= nullptr)
    {
        for (int i = 0;i<count;i++)
        {
            intArray[i] = i;
        }
    }

    if (intArray!= nullptr)
    {
        for (int i = 0;i<count;i++)
        {
            std::cout << intArray[i] << "\n";
        }
    }

    std::pmr::vector<int> number_vector(&memoryAllocator);
    number_vector.reserve(10);

    for (int i = 0; i<count; i++)
    {
        number_vector.push_back(i);
    }

    for (auto& vector : number_vector)
    {
        std::cout << vector << "\n";
    }
    std::pmr::string greeting("Welcome to Ajax Town!",&memoryAllocator);
    std::cout << greeting;
    return 0;
}