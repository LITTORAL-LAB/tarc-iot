// src/lora_manager.cpp
#include "lora_manager.h"

#include <LoRaWan_APP.h>

#include "dht11.h"  // Nossa estrutura de dados global
#include "mq135.h"
#include "soil.h"
#include "water_flow.h"

/* OTAA para*/
uint8_t devEui[] = {0x45, 0xD5, 0xE6, 0xD1, 0x24, 0x87, 0x78, 0xF6};
uint8_t appEui[] = {0x55, 0xE2, 0x77, 0x4F, 0xF3, 0x0A, 0x28, 0x16};
uint8_t appKey[] = {0x25, 0x7E, 0x97, 0xC9, 0x11, 0xBC, 0x96, 0x1B, 0x90, 0x10, 0x2C, 0xA2, 0x14, 0x42, 0x38, 0x92};

uint8_t nwkSKey[] = {0x15, 0xb1, 0xd0, 0xef, 0xa4, 0x63, 0xdf, 0xbe, 0x3d, 0x11, 0x18, 0x1e, 0x1e, 0xc7, 0xda, 0x85};
uint8_t appSKey[] = {0xd7, 0x2c, 0x78, 0x75, 0x8c, 0xdc, 0xca, 0xbf, 0x55, 0xee, 0x4a, 0x77, 0x8d, 0x16, 0xef, 0x67};
uint32_t devAddr = (uint32_t)0x007e6ae1;

uint16_t userChannelsMask[6] = {0xFF00, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000};

LoRaMacRegion_t loraWanRegion = ACTIVE_REGION;
DeviceClass_t loraWanClass = CLASS_C;
uint32_t appTxDutyCycle = 15000;  // Envia a cada 15 segundos
bool overTheAirActivation = true;
bool loraWanAdr = true;
bool isTxConfirmed = true;
uint8_t appPort = 2;
uint8_t confirmedNbTrials = 4;

// ----- FIM DA SEÇÃO COPIADA -----

// Handle de downlink (copiado do exemplo, mas sem a lógica da página web)
void downLinkDataHandle(McpsIndication_t* mcpsIndication) {
  Serial.printf("+REV DATA:%s,RXSIZE %d,PORT %d\r\n", mcpsIndication->RxSlot ? "RXWIN2" : "RXWIN1", mcpsIndication->BufferSize, mcpsIndication->Port);
  Serial.print("+REV DATA:");
  for (uint8_t i = 0; i < mcpsIndication->BufferSize; i++) {
    Serial.printf("%02X", mcpsIndication->Buffer[i]);
  }
  Serial.println();
}

/**
 * @brief Prepara o payload de envio LoRaWAN (appData)
 * * Esta função lê os dados da estrutura global g_appData (protegida por mutex)
 * e os compacta em um array de bytes (appData) para envio.
 */
static void prepareTxFrame(uint8_t port) {
  // Tenta pegar o mutex
  if (xSemaphoreTake(g_dataMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
    // === IMPORTANTE: NÃO ENVIE JSON VIA LORA ===
    // Compacte seus dados em bytes.
    // O formato Cayenne LPP é altamente recomendado para isso.
    //
    // Exemplo simples de compactação:
    // Temp: 2 bytes, Hum: 2 bytes

    // Converte float para int16_t (ex: 25.12 * 100 = 2512)
    int16_t temp_int = (int16_t)(g_appData.dht11.temperature * 100);
    int16_t hum_int = (int16_t)(g_appData.dht11.humidity * 100);

    // Limpa o payload anterior
    appDataSize = 0;

    // Adiciona Temperatura (2 bytes)
    appData[appDataSize++] = highByte(temp_int);
    appData[appDataSize++] = lowByte(temp_int);

    // Adiciona Umidade (2 bytes)
    appData[appDataSize++] = highByte(hum_int);
    appData[appDataSize++] = lowByte(hum_int);

    // ... adicione os outros dados (CO2, Umidade Solo, etc.) aqui ...

    // Libera o mutex
    xSemaphoreGive(g_dataMutex);
  } else {
    // Não conseguiu o mutex, envia um payload vazio ou antigo
    Serial.println("[LORA] Falha ao obter mutex, pulando envio.");
    appDataSize = 0;
  }
}

/**
 * @brief Função de inicialização do módulo LoRaWAN
 */
void initLoRaWAN() {
  Mcu.begin(HELTEC_BOARD, SLOW_CLK_TPYE);
  Serial.println("[INIT] LoRaWAN inicializado.");
}

/**
 * @brief Tarefa FreeRTOS que gerencia a máquina de estados LoRaWAN
 */
void taskManageLoRaWAN(void* pvParameters) {
  (void)pvParameters;
  Serial.println("[TASK] 'taskManageLoRaWAN' inicializada.");

  // Lógica do 'setup()' do exemplo LoRa
#if (LORAWAN_DEVEUI_AUTO)
  LoRaWAN.generateDeveuiByChipID();
#endif
  LoRaWAN.init(loraWanClass, loraWanRegion);
  LoRaWAN.setDefaultDR(3);  // Exemplo, ajuste conforme necessário

  // Loop principal da task (baseado no 'loop()' do exemplo)
  for (;;) {
    switch (deviceState) {
      case DEVICE_STATE_INIT: {
        LoRaWAN.join();
        break;
      }
      case DEVICE_STATE_JOIN: {
        // O estado muda para SEND automaticamente no sucesso
        LoRaWAN.join();
        break;
      }
      case DEVICE_STATE_SEND: {
        prepareTxFrame(appPort);
        LoRaWAN.send();
        deviceState = DEVICE_STATE_CYCLE;
        break;
      }
      case DEVICE_STATE_CYCLE: {
        txDutyCycleTime = appTxDutyCycle + randr(-APP_TX_DUTYCYCLE_RND, APP_TX_DUTYCYCLE_RND);
        LoRaWAN.cycle(txDutyCycleTime);
        deviceState = DEVICE_STATE_SLEEP;
        break;
      }
      case DEVICE_STATE_SLEEP: {
        LoRaWAN.sleep(loraWanClass);
        break;
      }
      default: {
        deviceState = DEVICE_STATE_INIT;
        break;
      }
    }

    // Pequeno delay para não sobrecarregar a CPU (a lógica LoRaWAN.sleep)
    // já cuida da maior parte do tempo de espera
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}