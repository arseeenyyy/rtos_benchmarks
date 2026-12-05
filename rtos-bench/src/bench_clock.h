#pragma once
#include <stdint.h>
#include "hardware/clocks.h"
#include "hardware/resets.h"
#include "hardware/structs/ticks.h"
#include "hardware/structs/timer.h"

#define DEMCR      (*(volatile uint32_t *)0xE000EDFC)
#define DWT_CTRL   (*(volatile uint32_t *)0xE0001000)
#define DWT_CYCCNT (*(volatile uint32_t *)0xE0001004)

static inline void bench_clock_init(void) {
    DEMCR |= (1u << 24);
    DWT_CTRL |= 1u;
    unreset_block_num_wait_blocking(RESET_TIMER1);
    ticks_hw->ticks[TICK_TIMER1].ctrl = 0;
    ticks_hw->ticks[TICK_TIMER1].cycles = 1;     /* 12 МГц, независимый эталон */
    ticks_hw->ticks[TICK_TIMER1].ctrl = 1;
}
static inline uint32_t bench_now(void)     { return DWT_CYCCNT; }                  /* такты clk_sys */
static inline uint32_t bench_clk_hz(void)  { return clock_get_hz(clk_sys); }
static inline uint32_t bench_ref_now(void) { return timer1_hw->timerawl; }         /* 12 МГц */
