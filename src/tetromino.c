#include "tetromino.h"
#include <stdlib.h>
#include <string.h>

tetromino_shape_t get_random_shape() { return (rand() % SHAPE_MAX); }

static const uint8_t I_SHAPE_DATA[4][4][4] = {
    // ROT_0
    {
        {0, 0, 0, 0},
        {1, 1, 1, 1},
        {0, 0, 0, 0},
        {0, 0, 0, 0},
    },
    // ROT_90
    {
        {0, 0, 1, 0},
        {0, 0, 1, 0},
        {0, 0, 1, 0},
        {0, 0, 1, 0},
    },
    // ROT_180
    {
        {0, 0, 0, 0},
        {0, 0, 0, 0},
        {1, 1, 1, 1},
        {0, 0, 0, 0},
    },
    // ROT_270
    {
        {0, 1, 0, 0},
        {0, 1, 0, 0},
        {0, 1, 0, 0},
        {0, 1, 0, 0},
    },
};

static const uint8_t O_SHAPE_DATA[4][4][4] = {
    // ROT_0
    {
        {0, 1, 1, 0},
        {0, 1, 1, 0},
        {0, 0, 0, 0},
        {0, 0, 0, 0},
    },
    // ROT_90
    {
        {0, 1, 1, 0},
        {0, 1, 1, 0},
        {0, 0, 0, 0},
        {0, 0, 0, 0},
    },
    // ROT_180
    {
        {0, 1, 1, 0},
        {0, 1, 1, 0},
        {0, 0, 0, 0},
        {0, 0, 0, 0},

    },
    // ROT_270
    {
        {0, 1, 1, 0},
        {0, 1, 1, 0},
        {0, 0, 0, 0},
        {0, 0, 0, 0},
    },
};

static const uint8_t T_SHAPE_DATA[4][4][4] = {
    // ROT_0
    {
        {0, 1, 0, 0},
        {1, 1, 1, 0},
        {0, 0, 0, 0},
        {0, 0, 0, 0},
    },
    // ROT_90
    {
        {0, 1, 0, 0},
        {0, 1, 1, 0},
        {0, 1, 0, 0},
        {0, 0, 0, 0},
    },
    // ROT_180
    {
        {0, 0, 0, 0},
        {1, 1, 1, 0},
        {0, 1, 0, 0},
        {0, 0, 0, 0},
    },
    // ROT_270
    {
        {0, 1, 0, 0},
        {1, 1, 0, 0},
        {0, 1, 0, 0},
        {0, 0, 0, 0},
    },
};

static const uint8_t S_SHAPE_DATA[4][4][4] = {
    // ROT_0
    {
        {0, 1, 1, 0},
        {1, 1, 0, 0},
        {0, 0, 0, 0},
        {0, 0, 0, 0},
    },
    // ROT_90
    {
        {0, 1, 0, 0},
        {0, 1, 1, 0},
        {0, 0, 1, 0},
        {0, 0, 0, 0},
    },
    // ROT_180
    {
        {0, 0, 0, 0},
        {0, 1, 1, 0},
        {1, 1, 0, 0},
        {0, 0, 0, 0},
    },
    // ROT_270
    {
        {1, 0, 0, 0},
        {1, 1, 0, 0},
        {0, 1, 0, 0},
        {0, 0, 0, 0},
    },
};

static const uint8_t Z_SHAPE_DATA[4][4][4] = {
    // ROT_0
    {
        {1, 1, 0, 0},
        {0, 1, 1, 0},
        {0, 0, 0, 0},
        {0, 0, 0, 0},
    },
    // ROT_90
    {
        {0, 0, 1, 0},
        {0, 1, 1, 0},
        {0, 1, 0, 0},
        {0, 0, 0, 0},
    },
    // ROT_180
    {
        {0, 0, 0, 0},
        {1, 1, 0, 0},
        {0, 1, 1, 0},
        {0, 0, 0, 0},
    },
    // ROT_270
    {
        {0, 1, 0, 0},
        {1, 1, 0, 0},
        {1, 0, 0, 0},
        {0, 0, 0, 0},
    },
};

static const uint8_t J_SHAPE_DATA[4][4][4] = {
    // ROT_0
    {
        {1, 0, 0, 0},
        {1, 1, 1, 0},
        {0, 0, 0, 0},
        {0, 0, 0, 0},
    },
    // ROT_90
    {
        {0, 1, 1, 0},
        {0, 1, 0, 0},
        {0, 1, 0, 0},
        {0, 0, 0, 0},
    },
    // ROT_180
    {
        {0, 0, 0, 0},
        {1, 1, 1, 0},
        {0, 0, 1, 0},
        {0, 0, 0, 0},
    },
    // ROT_270
    {
        {0, 1, 0, 0},
        {0, 1, 0, 0},
        {1, 1, 0, 0},
        {0, 0, 0, 0},
    },
};

static const uint8_t L_SHAPE_DATA[4][4][4] = {
    // ROT_0
    {
        {0, 0, 1, 0},
        {1, 1, 1, 0},
        {0, 0, 0, 0},
        {0, 0, 0, 0},
    },
    // ROT_90
    {
        {0, 1, 0, 0},
        {0, 1, 0, 0},
        {0, 1, 1, 0},
        {0, 0, 0, 0},
    },
    // ROT_180
    {
        {0, 0, 0, 0},
        {1, 1, 1, 0},
        {1, 0, 0, 0},
        {0, 0, 0, 0},
    },
    // ROT_270
    {
        {1, 1, 0, 0},
        {0, 1, 0, 0},
        {0, 1, 0, 0},
        {0, 0, 0, 0},
    },
};

// Array of pointers to piece data
const uint8_t (*TETROMINO_SHAPES[7])[4][4] = {
    I_SHAPE_DATA, O_SHAPE_DATA, T_SHAPE_DATA, S_SHAPE_DATA,
    Z_SHAPE_DATA, J_SHAPE_DATA, L_SHAPE_DATA};

tetromino_t *tetromino_init(void) {
        tetromino_t *tetromino = malloc(sizeof(tetromino_t));

        if (tetromino == NULL) {
                return NULL;
        }
        tetromino->shape_type = get_random_shape();
        tetromino->active = false;
        tetromino->position.x = 3;
        tetromino->position.y = 0;
        tetromino->rotation = ROT_0;

        memcpy(tetromino->shapes, TETROMINO_SHAPES[tetromino->shape_type],
               sizeof(tetromino->shapes));

        return tetromino;
}

void tetromino_destroy(tetromino_t *tetromino) {
        if (tetromino != NULL) {
                free(tetromino);
        }
}
