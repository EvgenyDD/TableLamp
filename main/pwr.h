#ifndef PWR_H__
#define PWR_H__

#include <stdbool.h>
#include <stdint.h>

void pwr_init(void);
void pwr_poll(uint32_t diff_ms);
void pwr_set_lvl(uint32_t lvl);

uint32_t pwr_get_lvl(void);
uint32_t pwr_get_permille(void);
float pwr_get_wt(void);

#endif // PWR_H__