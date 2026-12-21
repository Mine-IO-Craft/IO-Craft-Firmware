#ifndef __MC_DATA_H__
#define __MC_DATA_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    bool valid;
    int32_t value;
} mc_data_value_t;

typedef struct
{
    uint32_t generation;
    mc_data_value_t health;
    mc_data_value_t food;
    mc_data_value_t saturation;
    mc_data_value_t x;
    mc_data_value_t y;
    mc_data_value_t z;
    mc_data_value_t biome;
    mc_data_value_t level;
    mc_data_value_t difficulty;
    mc_data_value_t time;
    mc_data_value_t weather;
    mc_data_value_t speed;
    mc_data_value_t day;
    mc_data_value_t exp;
} mc_data_snapshot_t;

typedef enum
{
    MC_DATA_HEALTH = 0,
    MC_DATA_FOOD,
    MC_DATA_SATURATION,
    MC_DATA_X,
    MC_DATA_Y,
    MC_DATA_Z,
    MC_DATA_BIOME,
    MC_DATA_LEVEL,
    MC_DATA_DIFFICULTY,
    MC_DATA_TIME,
    MC_DATA_WEATHER,
    MC_DATA_SPEED,
    MC_DATA_DAY,
    MC_DATA_EXP,
} mc_data_field_t;

void mc_data_init(void);
void mc_data_set(mc_data_field_t field, int32_t value);
void mc_data_set_position(int32_t x, int32_t y, int32_t z);
void mc_data_get_snapshot(mc_data_snapshot_t *snapshot);

#ifdef __cplusplus
}
#endif

#endif
