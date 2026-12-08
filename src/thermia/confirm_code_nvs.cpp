#include "confirm_code_nvs.h"

// TODO(Phase B): sniff FC23 challenge from official GW once, store in NVS, then
// disconnect the official gateway permanently.

void confirmCodeInit(void) {}
bool confirmCodeIsPresent(void) { return false; }
bool confirmCodeLoad(uint8_t* out, size_t cap, size_t* outLen) {
  (void)out;
  (void)cap;
  if (outLen) {
    *outLen = 0;
  }
  return false;
}
bool confirmCodeSave(const uint8_t* data, size_t len) {
  (void)data;
  (void)len;
  return false;
}
