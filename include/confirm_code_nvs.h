#ifndef CONFIRM_CODE_NVS_H
#define CONFIRM_CODE_NVS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** Stub — Phase B: one-shot confirm/challenge code from official Online GW → NVS. */
#ifdef __cplusplus
extern "C" {
#endif

void confirmCodeInit(void);
bool confirmCodeIsPresent(void);
bool confirmCodeLoad(uint8_t* out, size_t cap, size_t* outLen);
bool confirmCodeSave(const uint8_t* data, size_t len);

#ifdef __cplusplus
}
#endif

#endif
