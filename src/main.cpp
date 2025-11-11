#include <Arduino.h>
#include <connect.h>
#include <dht11.h>
#include <lora_manager.h>
#include <mq135.h>
#include <soil.h>
#include <water_flow.h>

AppData_t g_appData;
SemaphoreHandle_t g_dataMutex;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n[INIT] Sistema iniciado.");

  // Inicialização
  initHumidity();
  initWiFi();
  // initMQ135();
  // initDHT11();
  initWaterFlow();

  // Tarefas do Sensor de Fluxo
  xTaskCreatePinnedToCore(taskReadWaterFlow, "ReadWaterFlow", 2048, NULL, 2, NULL, 1);
  xTaskCreatePinnedToCore(taskProcessWaterFlow, "ProcessWaterFlow", 2048, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(taskPostWaterFlow, "PostWaterFlow", 4096, NULL, 1, NULL, 1);

  // Criação das tarefas
  // xTaskCreatePinnedToCore(taskReadMQ135, "ReadMQ135", 2048, NULL, 2, NULL, 1);
  // xTaskCreatePinnedToCore(taskProcessMQ135, "ProcessMQ135", 4096, NULL, 2, NULL, 1);
  // xTaskCreatePinnedToCore(taskPostMQ135, "PostMQ135", 4096, NULL, 1, NULL, 1);

  // xTaskCreate(taskReadDHT11, "Read DHT11", 4096, NULL, 1, NULL);
  // xTaskCreate(taskProcessDHT11, "Process DHT11", 4096, NULL, 1, NULL);
  // xTaskCreate(taskPostDHT11, "Post DHT11", 4096, NULL, 1, NULL);

  xTaskCreatePinnedToCore(taskReadHumidity, "LeituraUmidade", 2048, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(taskProcessHumidity, "ProcessamentoUmidade", 2048, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(taskPostHumidity, "EnvioAPIUmidade", 4096, NULL, 1, NULL, 1);

  xTaskCreatePinnedToCore(taskManageLoRaWAN, "ManageLoRaWAN", 4096, NULL, 1, NULL, 0);
}

/* ==== Loop principal (não usado com FreeRTOS) ==== */
void loop() {
  vTaskDelay(portMAX_DELAY);
}