#pragma once

#include <Arduino.h>

/* ==== Definições e Constantes ==== */
#define FLOW_SENSOR_PIN     GPIO_NUM_32  // PINO PARA O SENSOR DE FLUXO. **NÃO USE O 32!**
#define QUEUE_SIZE_FLOW     16           // Tamanho da fila
#define CALIBRATION_FACTOR  2.25         // Fator de calibração para o sensor

// Estrutura de Dados para o Fluxo de Água
typedef struct
{
    float flowRate; // Taxa de fluxo em L/min
    int pulseCount; // Contagem de pulsos no intervalo
} FlowData_t;

/* ==== Protótipos das Funções ==== */

// Função de inicialização
void initWaterFlow();

// Funções das Tasks do FreeRTOS
void taskReadWaterFlow(void *pvParameters);
void taskProcessWaterFlow(void *pvParameters);
void taskPostWaterFlow(void *pvParameters);

// Função para envio dos dados para a API
bool postWaterFlowToAPI(const FlowData_t &data);

// Função da Interrupção (ISR - Interrupt Service Routine)
// IRAM_ATTR é crucial para rotinas de interrupção no ESP32
void IRAM_ATTR pulseCounter();