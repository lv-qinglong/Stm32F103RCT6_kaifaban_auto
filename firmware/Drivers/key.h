#ifndef KEY_H
#define KEY_H

#include <stdint.h>

typedef enum {
    KEY_ID_WKUP = 0,
    KEY_ID_0,
    KEY_ID_1,
    KEY_ID_COUNT
} KeyId;

typedef enum {
    KEY_EVT_NONE = 0,
    KEY_EVT_SHORT,
    KEY_EVT_LONG,
    KEY_EVT_REPEAT
} KeyEvent;

void Key_Init(void);
void Key_Task(uint32_t now_ms);
KeyEvent Key_PopEvent(KeyId id);
int Key_IsPressed(KeyId id);

#endif
