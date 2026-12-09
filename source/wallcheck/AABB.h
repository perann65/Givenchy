#pragma once
#include "../math/math.h"

#define _max(a,b)            (((a) > (b)) ? (a) : (b))
#define _min(a,b)            (((a) < (b)) ? (a) : (b))

namespace RBX {
    struct OBB final {
        Engine::Vector3 center;
        Engine::Vector3 halfSize;
        Engine::Vector3 axes[3]; // right, up, back (local axes)

        OBB(const Engine::Vector3& center, const Engine::Vector3& size, const Engine::CFrame& cf)
            : center(center), halfSize(size * 0.5f)
        {
            axes[0] = cf.right_vector; // local X
            axes[1] = cf.up_vector;    // local Y
            axes[2] = cf.back_vector;  // local Z
        }

        bool intersectsRay(const Engine::Vector3& rayOrigin, const Engine::Vector3& rayDir, float maxDistance) const {
            float tmin = 0.0f;
            float tmax = maxDistance;

            bool originInside = true;
            Engine::Vector3 p = center - rayOrigin;

            for (int i = 0; i < 3; ++i) {
                float e = axes[i].dot(p);
                float f = axes[i].dot(rayDir);

                const float EPSILON = 1e-6f;
                if (fabs(f) > EPSILON) {
                    float t1 = (e + halfSize[i]) / f;
                    float t2 = (e - halfSize[i]) / f;

                    if (t1 > t2) std::swap(t1, t2);

                    tmin = _max(tmin, t1);
                    tmax = _min(tmax, t2);

                    if (tmax < tmin) {
                        return false;
                    }
                }
                else {
                    if (-e - halfSize[i] > 0.0f || -e + halfSize[i] < 0.0f) {
                        return false;
                    }
                }
            }

            return true;
        }
    };
}
