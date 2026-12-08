#ifndef DHT11_H
#define DHT11_H

#include <stdint.h>

typedef struct {
    int16_t temp_x10;   /* 255 means 25.5 C; DHT11 has 0 decimal usually */
    uint8_t humi;       /* %RH integer */
    uint8_t valid;
    uint32_t last_ok_ms;
    uint16_t fail_count;
    uint16_t ok_count;
} Dht11Data;

void DHT11_Init(void);
int DHT11_Read(Dht11Data *out);
void DHT11_GetLatest(Dht11Data *out);

#endif
