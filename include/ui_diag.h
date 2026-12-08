#ifndef UI_DIAG_H
#define UI_DIAG_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void uiDiagCreate(void);
void uiDiagTick(void);
void uiDiagShow(void);
void uiDiagShowSettings(void);

#ifdef __cplusplus
}
#endif

#endif
