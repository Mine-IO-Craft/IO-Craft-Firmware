#ifndef __ROTARY_ENCODER_H__
#define __ROTARY_ENCODER_H__

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t rotary_encoder_init(void);

/*
 * Return accumulated whole-detent steps since the last call.
 * Positive: one direction, negative: the opposite direction.
 */
int rotary_encoder_take_steps(void);

#ifdef __cplusplus
}
#endif

#endif
