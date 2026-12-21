#include "mc_data.h"

#include <string.h>

#include "freertos/FreeRTOS.h"

static mc_data_snapshot_t data_state;
static portMUX_TYPE data_lock = portMUX_INITIALIZER_UNLOCKED;

static mc_data_value_t *data_field_ptr(mc_data_field_t field)
{
    switch (field)
    {
        case MC_DATA_HEALTH:     return &data_state.health;
        case MC_DATA_FOOD:       return &data_state.food;
        case MC_DATA_SATURATION: return &data_state.saturation;
        case MC_DATA_X:          return &data_state.x;
        case MC_DATA_Y:          return &data_state.y;
        case MC_DATA_Z:          return &data_state.z;
        case MC_DATA_BIOME:      return &data_state.biome;
        case MC_DATA_LEVEL:      return &data_state.level;
        case MC_DATA_DIFFICULTY: return &data_state.difficulty;
        case MC_DATA_TIME:       return &data_state.time;
        case MC_DATA_WEATHER:    return &data_state.weather;
        case MC_DATA_SPEED:      return &data_state.speed;
        case MC_DATA_DAY:        return &data_state.day;
        case MC_DATA_EXP:        return &data_state.exp;
        default:                 return NULL;
    }
}

void mc_data_init(void)
{
    taskENTER_CRITICAL(&data_lock);
    memset(&data_state, 0, sizeof(data_state));
    data_state.generation = 1;
    taskEXIT_CRITICAL(&data_lock);
}

void mc_data_set(mc_data_field_t field, int32_t value)
{
    taskENTER_CRITICAL(&data_lock);
    mc_data_value_t *slot = data_field_ptr(field);
    if (slot != NULL)
    {
        slot->value = value;
        slot->valid = true;
        data_state.generation++;
    }
    taskEXIT_CRITICAL(&data_lock);
}

void mc_data_set_position(int32_t x, int32_t y, int32_t z)
{
    taskENTER_CRITICAL(&data_lock);
    data_state.x.value = x;
    data_state.y.value = y;
    data_state.z.value = z;
    data_state.x.valid = true;
    data_state.y.valid = true;
    data_state.z.valid = true;
    data_state.generation++;
    taskEXIT_CRITICAL(&data_lock);
}

void mc_data_get_snapshot(mc_data_snapshot_t *snapshot)
{
    if (snapshot == NULL)
    {
        return;
    }

    taskENTER_CRITICAL(&data_lock);
    memcpy(snapshot, &data_state, sizeof(*snapshot));
    taskEXIT_CRITICAL(&data_lock);
}
