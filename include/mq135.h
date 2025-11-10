#pragma once


/* ==== Configurações gerais ==== */
#define MQ135_PIN GPIO_NUM_32
#define QUEUE_SIZE_MQ135 16

/* ==== Tipos ==== */
typedef struct
{
	int gas;
} MQ135Data_t;

void initMQ135();
void taskReadMQ135(void *pvParameters);
void taskProcessMQ135(void *pvParameters);
void taskPostMQ135(void *pvParameters);

float readMQ135Raw();
bool postToAPI(const MQ135Data_t &data);