#pragma once

/* Definições e Constantes */
#define HUMIDITY_SENSOR_PIN GPIO_NUM_33  // Defina o pino analógico onde o sensor de umidade está conectado 
#define QUEUE_SIZE_HUMIDITY 16         // Tamanho da fila para armazenar os dados de umidade


// Estrutura de Dados para Humidade
typedef struct
{
    float humidity;  // Valor da umidade lida
} HumidityData_t;

/* Funções */

void initHumidity();               // Função para inicializar o sensor de umidade
void taskReadHumidity(void *pvParameters); // Função para leitura contínua do sensor de umidade
void taskProcessHumidity(void *pvParameters); // Função para processar os dados do sensor de umidade
void taskPostHumidity(void *pvParameters);   // Função para enviar os dados para a API

// Função para ler o valor analógico do sensor de umidade
float readHumidityRaw();

bool postToAPI(const HumidityData_t &data); // Função para enviar os dados via HTTP POST

