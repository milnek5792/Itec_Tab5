#include "whitelist_writes.h"

// TODO(Phase D): W1 push + W3 read after unlocked session; wait ADOPTED republish.

void whitelistInit(void) {}
bool whitelistStageWrite(uint16_t paramId, int32_t value) {
  (void)paramId;
  (void)value;
  return false;
}
