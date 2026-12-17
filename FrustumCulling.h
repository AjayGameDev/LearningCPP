#pragma once
#include "Maths.h"
#include <vector>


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


inline void ComputeFrustumPlanes(FrustumPlane& frustumPlane)
{
    frustumPlane.nx_abs = std::abs(frustumPlane.nx);
    frustumPlane.ny_abs = std::abs(frustumPlane.ny);
    frustumPlane.nz_abs = std::abs(frustumPlane.nz);

}

inline void FrustumCulling(std::vector<FrustumPlane>& frustumPlanes,BoundingBoxes& boundingBoxes,std::vector<uint8_t>& inFrustum,uint32_t start,uint32_t end)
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

inline float RandomFloat(float min, float max)
{
    return min + (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX)) * (max - min);
}

