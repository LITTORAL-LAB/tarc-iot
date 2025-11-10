#pragma once

#include <Arduino.h>

#define QUEUE_SIZE_DHT11 16

typedef struct
{
    float temperature;
    float humidity;
} DHTData_t;

/* ==== Configurações ==== */
#define DHT_PIN GPIO_NUM_15         // Pino onde o DHT11 está conectado

void initDHT11();
void taskReadDHT11(void *pvParameters);
void taskProcessDHT11(void *pvParameters);
void taskPostDHT11(void *pvParameters);
bool postDHT11ToAPI(const DHTData_t &data);
