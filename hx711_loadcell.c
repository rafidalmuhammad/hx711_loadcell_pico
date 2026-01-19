#include <stdio.h>
#include "pico/stdlib.h"

#define HX711_DT  8
#define HX711_SCK 9

void hx711_init() {
    gpio_disable_pulls(HX711_DT);
    gpio_disable_pulls(HX711_SCK);
    gpio_set_function(HX711_DT, GPIO_FUNC_SIO);
    gpio_set_function(HX711_SCK, GPIO_FUNC_SIO);

    gpio_init(HX711_DT);
    gpio_set_dir(HX711_DT, GPIO_IN);

    gpio_init(HX711_SCK);
    gpio_set_dir(HX711_SCK, GPIO_OUT);
    gpio_put(HX711_SCK, 0);
}

int32_t hx711_read() {
    // Wait for data ready (DT goes LOW)
    while (gpio_get(HX711_DT)) {
        tight_loop_contents();
    }

    int32_t value = 0;

    for (int i = 0; i < 24; i++) {
        gpio_put(HX711_SCK, 1);
        sleep_us(2);  // critical timing
        value = (value << 1) | gpio_get(HX711_DT);
        gpio_put(HX711_SCK, 0);
        sleep_us(2);
    }

    // Set gain = 128 (1 extra pulse)
    gpio_put(HX711_SCK, 1);
    sleep_us(2);
    gpio_put(HX711_SCK, 0);
    sleep_us(2);

    // Convert to signed 24-bit
    if (value & 0x800000) {
        value |= 0xFF000000;
    }

    return value;
}

int32_t hx711_read_avg(int n) {
    int64_t sum = 0;
    for (int i = 0; i < n; i++) {
        sum += hx711_read();
    }
    return sum / n;
}

int main() {
    stdio_init_all();
    sleep_ms(2000);

    hx711_init();

    printf("DT = %d\n", gpio_get(HX711_DT));
    sleep_ms(500);
    int32_t tare = 0;

    while (true) {

        int32_t avg = hx711_read_avg(5);
        if (stdio_usb_connected()) {
            int c = getchar_timeout_us(0);
            if (c != PICO_ERROR_TIMEOUT) {
                tare = avg;
                printf("Tared! Offset = %ld\n", tare);
            }
        }
        int32_t net = avg - tare;
        float force = net * (0.98/56500);

        printf("Force: %.3f\n", force);
    }
}
