#include <iostream>
#include "Timer.h"
#include "Threadpool.h"
#include "Maths.h"


using largeInt = unsigned long long;


struct Plane
{
    Vector3 normal;
    float distance = 0; // perpendicular distance from origin
};

struct AABB
{
    Vector3 center;
    Vector3 halfExtent;
};

struct BoundingBoxes
{
    std::vector<float> cx,cy,cz;
    std::vector<float> ex,ey,ez;

    void Reserve(uint32_t size)
    {
        cx.reserve(size);
        cy.reserve(size);
        cz.reserve(size);

        ex.reserve(size);
        ey.reserve(size);
        ez.reserve(size);

    }
};

struct FrustumPlane
{
    float nx,ny,nz,d;
    float nx_abs,ny_abs,nz_abs;
};

void CalculateEvenSum(largeInt start,largeInt end,largeInt& sum)
{
    largeInt localSum = 0;

    for (largeInt i = start; i <= end; ++i)
    {
        if ((i&1) == 0)
        {
            localSum += i;
        }
    }

    sum = localSum;
}

void CalculateOddSum(largeInt start,largeInt end,largeInt& sum)
{
    largeInt localSum = 0;

    for (largeInt i = start; i <= end; ++i)
    {
        if ((i&1) == 1)
        {
            localSum += i;
        }
    }

    sum = localSum;

}

void ComputeFrustumPlanes(FrustumPlane& frustumPlane)
{
    frustumPlane.nx_abs = std::abs(frustumPlane.nx);
    frustumPlane.ny_abs = std::abs(frustumPlane.ny);
    frustumPlane.nz_abs = std::abs(frustumPlane.nz);

}

void FrustumCulling(std::vector<FrustumPlane>& frustumPlanes,BoundingBoxes& boundingBoxes,std::vector<uint8_t>& inFrustum,uint32_t start,uint32_t end)
{

    float r = 0,s = 0;

    const float* __restrict cx = boundingBoxes.cx.data();
    const float* __restrict cy = boundingBoxes.cy.data();
    const float* __restrict cz = boundingBoxes.cz.data();

    const float* __restrict ex = boundingBoxes.ex.data();
    const float* __restrict ey = boundingBoxes.ey.data();
    const float* __restrict ez = boundingBoxes.ez.data();

    uint8_t* __restrict infrustum = inFrustum.data();




    for (uint32_t i = start; i < end; ++i)
    {
        infrustum[i] = 1;
    }


    for (int j = 0; j < 6; ++j)
    {

        const float nx      =  frustumPlanes[j].nx;
        const float ny      =  frustumPlanes[j].ny;
        const float nz      =  frustumPlanes[j].nz;
        const float nx_abs  =  frustumPlanes[j].nx_abs;
        const float ny_abs  =  frustumPlanes[j].ny_abs;
        const float nz_abs  =  frustumPlanes[j].nz_abs;
        const float d       =  frustumPlanes[j].d;


        for (uint32_t i = start; i < end; i++)
        {
            // s = n.c + d
            s = nx * cx[i] + ny * cy[i] + nz * cz[i] + d;
            // r = |n|.e
            r = nx_abs * ex[i] + ny_abs * ey[i] + nz_abs * ez[i];


            infrustum[i] &= static_cast<uint8_t>(s+r >= 0);
            /*
                (s + r) >= 0.0f evaluates to a bool:
                                                     • true = 1 (in binary: 00000001)
                                                     • false = 0 (in binary: 00000000)
                The &= operator is Bitwise AND:
                                               • 1 & 1 = 1 (Was visible, passed this plane -> stays visible)
                                               • 1 & 0 = 0 (Was visible, failed this plane -> becomes culled)
                                               • 0 & 1 = 0 (Already failed an earlier plane, passed this one -> stays culled!)
                                               • 0 & 0 = 0 (Already failed, failed again -> stays culled!)
                Once a box's flag hits 0, no future plane can ever turn it back into 1. That gives the exact same result as if (s + r < 0) break;, without a single if statement.
             */

        }

    }



}
float RandomFloat(float min, float max)
{
    return min + (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX)) * (max - min);
}



int main()
{

    Timer timer;

    uint32_t threadCount = std::thread::hardware_concurrency();
    //threadCount /= 2; // try to create threads for every  physical core[8] instead of  logical cores which is 16
    Threadpool threadpool((threadCount) - 1); // main thread will participate too

    //std::cout << "Thread count: " << threadCount << "\n"; // total threads includes this one
    //std::cout << "Main thread ID: " << std::this_thread::get_id() << "\n"; // main thread id



    // -------------------------------------------------------------------- Creating frustum planes

    std::vector<FrustumPlane> frustumPlanes;
    frustumPlanes.reserve(6);
    for (int i = 0; i < 6; ++i)
    {
        FrustumPlane plane;
        Vector3 normal = Vector3(RandomFloat(-1.0f, 1.0f),RandomFloat(-1.0f, 1.0f),RandomFloat(-1.0f, 1.0f));
        normal.Normalize();
        plane.nx = normal.x;
        plane.ny = normal.y;
        plane.nz = normal.z;
        plane.d = RandomFloat(-50.0f, 50.0f);

        frustumPlanes.push_back(plane);
    }

    for (auto& frustum_plane: frustumPlanes)
    {
        ComputeFrustumPlanes(frustum_plane);
    }



    // -------------------------------------------------------------------- Creating bounding boxes
    BoundingBoxes boundingBoxes;
    uint32_t boundigBoxesCount = 100'000;
    boundingBoxes.Reserve(boundigBoxesCount);

    std::vector<uint8_t> inFrustum;
    inFrustum.reserve(boundigBoxesCount);

    for (int i = 0; i < boundigBoxesCount; ++i)
    {
        boundingBoxes.cx.push_back(RandomFloat(-500.0f, 500.0f));
        boundingBoxes.cy.push_back(RandomFloat(-500.0f, 500.0f));
        boundingBoxes.cz.push_back(RandomFloat(-500.0f, 500.0f));

        boundingBoxes.ex.push_back(RandomFloat(0.5f, 10.0f));
        boundingBoxes.ey.push_back(RandomFloat(0.5f, 10.0f));
        boundingBoxes.ez.push_back(RandomFloat(0.5f, 10.0f));


        inFrustum.push_back(0);
    }


    timer.startTimer();
    uint32_t count = inFrustum.size();

    uint32_t chunkSize = ((count / threadCount) + 63) & ~63u; // make sure it is multiple of 64 to avoid false sharing
    uint32_t start = 0;
    uint32_t end = std::min(start + chunkSize,count);
    const uint32_t chunks = (count + chunkSize - 1) / chunkSize;

    for (int c = 0; c < chunks; ++c)
    {

        //FrustumCulling(frustumPlanes,boundingBoxes,inFrustum,start,end);
        threadpool.Enqueue([&,start,end](){ FrustumCulling(frustumPlanes,boundingBoxes,inFrustum,start,end); }); // [&] = take all variables by reference [&,start,end] explicitly told to copy start,end instead of reference

        start += chunkSize;
        end    = std::min(start + chunkSize,count);
    }

    threadpool.Wait();

    timer.endTimer();

    uint32_t visibilityCounter = 0;
    for (uint8_t in_frustum: inFrustum)
    {
        visibilityCounter += in_frustum;
    }

    std::cout << "Total visible objects: " << visibilityCounter << "\n";

    timer.startTimer();

    start = 0;
    end = std::min(start + chunkSize,count);

    for (int c = 0; c < chunks; ++c)
    {

        //FrustumCulling(frustumPlanes,boundingBoxes,inFrustum,start,end);
        threadpool.Enqueue([&,start,end](){ FrustumCulling(frustumPlanes,boundingBoxes,inFrustum,start,end); }); // [&] = take all variables by reference [&,start,end] explicitly told to copy start,end instead of reference

        start += chunkSize;
        end    = std::min(start + chunkSize,count);
    }

    threadpool.Wait();

    timer.endTimer();


    timer.startTimer();

    start = 0;
    end = std::min(start + chunkSize,count);

    for (int c = 0; c < chunks; ++c)
    {

        //FrustumCulling(frustumPlanes,boundingBoxes,inFrustum,start,end);
        threadpool.Enqueue([&,start,end](){ FrustumCulling(frustumPlanes,boundingBoxes,inFrustum,start,end); }); // [&] = take all variables by reference [&,start,end] explicitly told to copy start,end instead of reference

        start += chunkSize;
        end    = std::min(start + chunkSize,count);
    }

    threadpool.Wait();

    timer.endTimer();

    timer.startTimer();

    start = 0;
    end = std::min(start + chunkSize,count);

    for (int c = 0; c < chunks; ++c)
    {

        //FrustumCulling(frustumPlanes,boundingBoxes,inFrustum,start,end);
        threadpool.Enqueue([&,start,end](){ FrustumCulling(frustumPlanes,boundingBoxes,inFrustum,start,end); }); // [&] = take all variables by reference [&,start,end] explicitly told to copy start,end instead of reference

        start += chunkSize;
        end    = std::min(start + chunkSize,count);
    }

    threadpool.Wait();

    timer.endTimer();

    largeInt count_OddEven = 1'00'000'000;
    largeInt chunkSize_OddEven = ( (count_OddEven / threadCount) + 63 ) & ~63ull;
    largeInt start_OddEven = 1;
    largeInt end_OddEven = std::min(start_OddEven + chunkSize_OddEven - 1,count_OddEven);
    largeInt chunks_OddEven = (count_OddEven + chunkSize_OddEven - 1) / chunkSize_OddEven;
    std::vector<largeInt> sum_Odd(chunks_OddEven,0),sum_Even(chunks_OddEven,0);
    largeInt sum = 0;

    timer.startTimer();

    for (largeInt i = 0; i < chunks_OddEven; ++i)
    {
        threadpool.Enqueue([&,start_OddEven,end_OddEven,i](){ CalculateEvenSum(start_OddEven,end_OddEven,sum_Even[i]); });
        threadpool.Enqueue([&,start_OddEven,end_OddEven,i](){ CalculateOddSum(start_OddEven,end_OddEven,sum_Odd[i]); });

        start_OddEven += chunkSize_OddEven;
        end_OddEven    = std::min(start_OddEven + chunkSize_OddEven - 1,count_OddEven);
    }


    threadpool.Wait();

    sum = 0;
    for (int i = 0; i < chunks_OddEven; ++i)
    {
        sum += sum_Even[i];
    }

    std::cout << "Even sum is: "  << sum << "\n";

    sum = 0;

    for (int i = 0; i < chunks_OddEven; ++i)
    {
        sum += sum_Odd[i];
    }

    std::cout << "Odd sum is: "  << sum << "\n";

    timer.endTimer();


    return 0;
}

/*

Base code with branches,repeated writes to infrustum,harder to vectorize code :

    Elapsed time: 1.6298 ms
    Total visible objects: 10477

*/

/*

1. Loop Order + Branchless (&=): Arranged the inner loop so consecutive boxes (cx[i], cx[i+1], cx[i+2]...) sit side-by-side in memory with no if/break interrupting them.
2. L1 Cache Chunking (1024): Kept all 6 arrays inside the 32 KB L1 cache across all 6 planes so the CPU wasn't waiting on RAM.
3. __restrict Pointers (The Unlock): Without __restrict, the compiler saw uint8_t* vis and float* cx, feared they might overlap in memory, and refused to emit SIMD vector instructions. The moment you added __restrict, the compiler emitted AVX2/SSE vector instructions (vfmadd, vcmpps, vpand), processing 8 boxes per clock cycle instead of 1.

    Elapsed time: 0.1750 ms
    Total visible objects: 10477
*/