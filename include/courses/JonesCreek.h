#ifndef JONES_CREEK_H
#define JONES_CREEK_H

#include "GolfCourse.h"

// ========================================
// Jones Creek Golf Course
// Evans, Georgia
// ========================================

namespace JonesCreek {

    constexpr const char* COURSE_NAME = "Jones Creek";

    // ====================================
    // Hole 8 - Par 5
    // ====================================

    constexpr GolfHole HOLE_8 = {

        8,  // Hole number
        5,  // Par

        // White tee
        {
            33.55503,
            -82.10260
        },

        // Green coordinates
        {
            // Front
            {
                33.55177,
                -82.10006
            },

            // Center
            {
                33.55165,
                -82.10003
            },

            // Back
            {
                33.55149,
                -82.10005
            }
        }
    };

}

#endif