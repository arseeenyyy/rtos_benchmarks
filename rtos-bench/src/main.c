#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/time.h"
#include "FreeRTOS.h"
#include "task.h"
#include "bench_clock.h"

#define LED_PIN       PICO_DEFAULT_LED_PIN
#define SAMPLES       5000
#define WARMUP        200
#define PERIOD_TICKS  1

typedef enum { SC_IDLE, SC_CPU_HOG, SC_IRQ_LOAD, SC_COUNT } scenario_t;
static const char *sc_name[SC_COUNT] = { "idle", "cpu_hog", "irq_load" };

static uint32_t samples[SAMPLES];
static TaskHandle_t hog_handle;
static repeating_timer_t irq_timer;

/* Низкоприоритетная задача: крутится на CPU, пока её не разбудят */
static void hog_task(void *arg) {
    (void)arg;
    vTaskSuspend(NULL);
    for (;;) { __asm volatile("nop"); }
}

/* Нагрузка прерываниями: 20 мкс работы каждые 100 мкс (20% CPU) */
static bool irq_load_cb(repeating_timer_t *rt) {
    (void)rt;
    busy_wait_us_32(20);
    return true;
}

static void scenario_begin(scenario_t s) {
    if (s == SC_CPU_HOG)  vTaskResume(hog_handle);
    if (s == SC_IRQ_LOAD) add_repeating_timer_us(-100, irq_load_cb, NULL, &irq_timer);
}
static void scenario_end(scenario_t s) {
    if (s == SC_CPU_HOG)  vTaskSuspend(hog_handle);
    if (s == SC_IRQ_LOAD) cancel_repeating_timer(&irq_timer);
}

/* Интервал между пробуждениями периодической задачи, в тактах bench_clock */
static void run_jitter(void) {
    TickType_t wake = xTaskGetTickCount();
    uint32_t prev = bench_now();
    for (int i = -WARMUP; i < SAMPLES; i++) {
        vTaskDelayUntil(&wake, PERIOD_TICKS);
        uint32_t now = bench_now();
        if (i >= 0) samples[i] = now - prev;   /* беззнаковая разность, переполнение безопасно */
        prev = now;
    }
}

static void dump(const char *name) {
    for (int i = 0; i < SAMPLES; i++)
        printf("%s,%lu\n", name, (unsigned long)samples[i]);   /* печать только после теста */
}

static void bench_task(void *arg) {
    (void)arg;
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    for (;;) {
        /* ждём команду 'r' с хоста */
        int polls = 0;
        while (getchar_timeout_us(0) != 'r') {
            if (++polls % 200 == 0) printf("# ready\n");
            vTaskDelay(pdMS_TO_TICKS(10));
        }

        /* диагностика DWT */
        DEMCR |= (1u << 24);
        DWT_CTRL |= 1u;
        uint32_t c0 = DWT_CYCCNT, c1 = DWT_CYCCNT;
        printf("# dwt_ctrl=0x%08lx nocyccnt=%lu cyc_delta=%lu\n",
               (unsigned long)DWT_CTRL, (unsigned long)((DWT_CTRL >> 25) & 1),
               (unsigned long)(c1 - c0));
        printf("# start clk_hz=%lu samples=%d period_us=%d sys_hz=%lu\n",
               (unsigned long)bench_clk_hz(), SAMPLES,
               (int)(1000000 / configTICK_RATE_HZ), (unsigned long)clock_get_hz(clk_sys));

        for (int s = 0; s < SC_COUNT; s++) {
            gpio_put(LED_PIN, 1);
            scenario_begin((scenario_t)s);
            vTaskDelay(pdMS_TO_TICKS(100));    /* дать нагрузке установиться */
            run_jitter();
            scenario_end((scenario_t)s);
            gpio_put(LED_PIN, 0);
            dump(sc_name[s]);
            vTaskDelay(pdMS_TO_TICKS(300));    /* дать USB успокоиться */
        }
        printf("# done\n");
    }
}

int main(void) {
    stdio_init_all();
    bench_clock_init();
    xTaskCreate(bench_task, "bench", 2048, NULL, 4, NULL);
    xTaskCreate(hog_task,   "hog",    256, NULL, 1, &hog_handle);
    vTaskStartScheduler();
    for (;;) {}
}
