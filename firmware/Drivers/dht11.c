#include "dht11.h"
#include "board_config.h"
#include "gpio_util.h"
#include "delay.h"

static Dht11Data s_latest;

static void dht_pin_out(void)
{
    GPIO_ConfigPin(DHT11_PORT, DHT11_PIN, GPIO_MODE_OUT_OD_50MHZ);
}

static void dht_pin_in(void)
{
    GPIO_ConfigPin(DHT11_PORT, DHT11_PIN, GPIO_MODE_IN_FLOATING);
}

static int dht_read_level(void)
{
    return GPIO_ReadPin(DHT11_PORT, DHT11_PIN);
}

static int dht_wait_level(int level, uint32_t timeout_us)
{
    while (timeout_us--) {
        if (dht_read_level() == level) {
            return 0;
        }
        Delay_us(1);
    }
    return -1;
}

void DHT11_Init(void)
{
    dht_pin_out();
    GPIO_WritePin(DHT11_PORT, DHT11_PIN, 1);
    s_latest.valid = 0;
    s_latest.fail_count = 0;
    s_latest.ok_count = 0;
}

int DHT11_Read(Dht11Data *out)
{
    uint8_t data[5] = {0};
    uint32_t t0;

    /* Host start: low >= 18ms, then high 20-40us */
    dht_pin_out();
    GPIO_WritePin(DHT11_PORT, DHT11_PIN, 0);
    Delay_ms(20);
    GPIO_WritePin(DHT11_PORT, DHT11_PIN, 1);
    Delay_us(30);
    dht_pin_in();

    /* Sensor response: low 80us, high 80us */
    if (dht_wait_level(0, 100) != 0) {
        goto fail;
    }
    if (dht_wait_level(1, 100) != 0) {
        goto fail;
    }
    if (dht_wait_level(0, 100) != 0) {
        goto fail;
    }

    for (int i = 0; i < 40; i++) {
        if (dht_wait_level(1, 80) != 0) {
            goto fail;
        }
        t0 = 0;
        while (dht_read_level() == 1) {
            Delay_us(1);
            if (++t0 > 90) {
                goto fail;
            }
        }
        data[i / 8] <<= 1;
        if (t0 > 40) {
            data[i / 8] |= 1;
        }
    }

    uint8_t sum = (uint8_t)(data[0] + data[1] + data[2] + data[3]);
    if (sum != data[4]) {
        goto fail;
    }

    /* DHT11: humidity integer, temp integer (decimal often 0) */
    out->humi = data[0];
    out->temp_x10 = (int16_t)(data[2] * 10 + (data[3] % 10));
    if (data[2] & 0x80) {
        out->temp_x10 = (int16_t)(-((data[2] & 0x7F) * 10));
    }
    out->valid = 1;
    out->last_ok_ms = millis();
    out->ok_count = (uint16_t)(s_latest.ok_count + 1);
    out->fail_count = s_latest.fail_count;
    s_latest = *out;
    dht_pin_out();
    GPIO_WritePin(DHT11_PORT, DHT11_PIN, 1);
    return 0;

fail:
    s_latest.valid = 0;
    s_latest.fail_count++;
    *out = s_latest;
    dht_pin_out();
    GPIO_WritePin(DHT11_PORT, DHT11_PIN, 1);
    return -1;
}

void DHT11_GetLatest(Dht11Data *out)
{
    *out = s_latest;
}
