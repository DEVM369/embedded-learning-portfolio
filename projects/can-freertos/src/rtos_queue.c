#include "board.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

typedef struct {
    TickType_t elapsed;
    unsigned sample;
    unsigned absolute;
} Sample;

static QueueHandle_t samples;

static void producer(void *argument)
{
    (void)argument;
    for (;;) {
        for (unsigned absolute = 0; absolute <= 1; ++absolute) {
            const TickType_t start = xTaskGetTickCount();
            TickType_t scheduled = start;
            for (unsigned i = 0; i < 5; ++i) {
                Sample item = {xTaskGetTickCount() - start, i, absolute};
                if (xQueueSend(samples, &item, 0) != pdPASS) { stop_with_error("queue full"); }
                /* Model a three-tick acquisition by blocking this producer. */
                vTaskDelay(pdMS_TO_TICKS(3));
                if (absolute) {
                    xTaskDelayUntil(&scheduled, pdMS_TO_TICKS(20));
                } else {
                    vTaskDelay(pdMS_TO_TICKS(20));
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

static void consumer(void *argument)
{
    (void)argument;
    for (;;) {
        Sample item;
        if (xQueueReceive(samples, &item, portMAX_DELAY) == pdPASS) {
            log_text(item.absolute ? "absolute " : "relative ");
            log_uint(item.sample); log_text(" tick="); log_uint(item.elapsed);
            log_text("\r\n");
        }
    }
}

int main(void)
{
    board_init();
    samples = xQueueCreate(4, sizeof(Sample));
    if (!samples) { stop_with_error("queue allocation"); }
    if (xTaskCreate(producer, "producer", 256, NULL, 2, NULL) != pdPASS ||
        xTaskCreate(consumer, "console", 256, NULL, 1, NULL) != pdPASS) {
        stop_with_error("task allocation");
    }
    vTaskStartScheduler();
    stop_with_error("scheduler returned");
}
