#ifndef UI_H__
#define UI_H__

#include "debounce.h"
#include <stdint.h>

void ui_init(void);
void ui_poll(uint32_t diff_ms);
void ui_poll_pre(uint32_t diff_ms);

extern uint16_t tp_last_sns[];
extern debounce_t btn, btn_tp[];

#endif // UI_H__