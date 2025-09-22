#ifndef TETROMINO_H_
#define TETROMINO_H_

#include "utils.h"
#include <stdbool.h>
#include <stdint.h>

typedef enum {
        SHAPE_I,
        SHAPE_O,
        SHAPE_T,
        SHAPE_S,
        SHAPE_Z,
        SHAPE_J,
        SHAPE_L,
        SHAPE_MAX
} tetromino_shape_t;

typedef struct {
        uint8_t shapes[4][4][4];
        point_t position;
        rotation_t rotation;
        tetromino_shape_t shape_type;
        bool active;
} tetromino_t;

tetromino_shape_t get_random_shape();
tetromino_t *tetromino_init(void);

void tetromino_destroy(tetromino_t *tetromino);
#endif // TETROMINO_H_
