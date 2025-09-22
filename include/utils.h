#ifndef UTILS_H_
#define UTILS_H_

#include <stdint.h>

typedef enum
{
        ROT_0,
        ROT_90,
        ROT_180,
        ROT_270,
} rotation_t;

typedef struct
{
        int32_t x;
        int32_t y;
} point_t;

typedef enum
{
        UP,
        DOWN,
        LEFT,
        RIGHT,
} direction_t;

typedef enum
{
        ROT_CLOCKWISE,
        ROT_COUNTERCLOCKWISE,
} rotation_dir_t;
#endif // UTILS_H_
