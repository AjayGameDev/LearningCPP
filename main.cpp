#include <iostream>
#include "Timer.h"
#include "Threadpool.h"
#include "FrustumCulling.h"




int main()
{

    Timer timer;


    uint32_t threadCount = std::thread::hardware_concurrency();
    Threadpool threadpool((threadCount/2) - 1); // main thread will participate too


    // -------------------------------------------------------------------- Creating frustum planes

    std::vector<FrustumPlane> frustumPlanes;
    frustumPlanes.reserve(6);
    for (int i = 0; i < 6; ++i)
    {
        FrustumPlane plane{};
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









    return 0;
}

