#ifndef WHITELIST_WRITES_H
#define WHITELIST_WRITES_H

#include <stdbool.h>
#include <stdint.h>

/** Stub — Phase D: Connect whitelist writes (1012/1000/1363/1070) after session. */
#ifdef __cplusplus
extern "C" {
#endif

void whitelistInit(void);
bool whitelistStageWrite(uint16_t paramId, int32_t value);

#ifdef __cplusplus
}
#endif

#endif
