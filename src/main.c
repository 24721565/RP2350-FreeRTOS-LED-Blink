#include <stdio.h>
#include <stdbool.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "FreeRTOS.h"
#include "task.h"

// LED connected to GPIO 2
#define LED_PIN 2

// Hook: called on stack overflow
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
    panic("Stack overflow in task: %s\n", pcTaskName);
}

// Hook: called on malloc failure
void vApplicationMallocFailedHook(void) {
    panic("malloc failed");
}

// Task: Blink LED on GPIO 2 every 500ms
static void ledBlinkTask(void *pvParameters) {
    // Initialize GPIO 2 as output
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    while (true) {
        gpio_put(LED_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(500));

        gpio_put(LED_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

int main(void) {
    // Initialize all standard I/O (USB serial)
    stdio_init_all();

    // Create the LED blink task
    xTaskCreate(
        ledBlinkTask,           // Task function
        "LED_Blink",            // Name (for debugging)
        1024,                   // Stack size (words)
        NULL,                   // Parameters
        tskIDLE_PRIORITY + 1,   // Priority
        NULL                    // Task handle
    );

    // Start the FreeRTOS scheduler (this never returns)
    vTaskStartScheduler();

    // Should never reach here
    while (true) {}
    return 0;
}
