// include/lora_manager.h
#pragma once
#include <Arduino.h>

#include "dht11.h"
#include "mq135.h"

typedef struct {
  DHTData_t dht11;
  MQ135Data_t mq135;
  // float soilHumidity;
  // float waterFlowRate;
} AppData_t;

extern AppData_t g_appData;  // Armazena os últimos dados válidos
extern SemaphoreHandle_t g_dataMutex;

extern uint8_t devEui[];
extern uint8_t appEui[];
extern uint8_t appKey[];

extern uint8_t nwkSKey[];
extern uint8_t appSKey[];
extern uint32_t devAddr;

extern uint16_t userChannelsMask[6];

void initLoRaWAN();
void taskManageLoRaWAN(void* pvParameters);
