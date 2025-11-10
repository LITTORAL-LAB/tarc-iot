#include <Arduino.h>
#include <water_flow.h>
#include <api.h>
#include <connect.h>

#define READ_INTERVAL_MS 1000 // Intervalo de cálculo e leitura (1 segundo)

/* ==== Variáveis Globais e Filas ==== */
volatile int pulseCount = 0; // 'volatile' é essencial para variáveis usadas em interrupções

QueueHandle_t queueRawFlow;
QueueHandle_t queueProcessedFlow;

/* ==== Rotina de Interrupção ==== */
// Conta os pulsos do sensor
void IRAM_ATTR pulseCounter()
{
    pulseCount++;
}

/* ==== Inicialização ==== */
void initWaterFlow()
{
    // Configura o pino do sensor
    pinMode(FLOW_SENSOR_PIN, INPUT_PULLUP);

    // Anexa a interrupção ao pino, acionada na borda de subida (RISING)
    attachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN), pulseCounter, RISING);

    // Cria as filas para comunicação entre as tasks
    queueRawFlow = xQueueCreate(QUEUE_SIZE_FLOW, sizeof(FlowData_t));
    queueProcessedFlow = xQueueCreate(QUEUE_SIZE_FLOW, sizeof(FlowData_t));

    if (queueRawFlow == NULL || queueProcessedFlow == NULL)
    {
        Serial.println("[ERRO] Falha ao criar filas do Sensor de Fluxo!");
        while (1); // Trava se não conseguir criar as filas
    }
    Serial.println("[INIT] Sensor de fluxo de água inicializado.");
}

/* ==== Tarefa: Leitura e Cálculo ==== */
void    taskReadWaterFlow(void *pvParameters)
{
    (void)pvParameters;
    Serial.println("[TASK] 'taskReadWaterFlow' inicializada.");
    
    unsigned long oldTime = 0;
    FlowData_t data;

    for (;;)
    {
        // Aguarda o intervalo definido
        vTaskDelay(pdMS_TO_TICKS(READ_INTERVAL_MS));
        
        // --- Seção Crítica: Desabilita interrupções para ler a variável compartilhada ---
        detachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN));
        
        int currentPulseCount = pulseCount; // Copia o valor para uma variável local
        pulseCount = 0; // Zera o contador para a próxima medição
        
        // Reabilita a interrupção o mais rápido possível
        attachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN), pulseCounter, RISING);
        // --- Fim da Seção Crítica ---

        // Calcula a taxa de fluxo em L/min
        // 1. (1000.0 / READ_INTERVAL_MS) -> Fator de correção para 1 segundo
        // 2. * currentPulseCount -> Pulsos por segundo
        // 3. / CALIBRATION_FACTOR -> Vazão em mL/s
        // 4. * 60 / 1000 -> Converte de mL/s para L/min
        float flowRate = ((1000.0 / READ_INTERVAL_MS) * currentPulseCount) / CALIBRATION_FACTOR;
        flowRate = flowRate * 60 / 1000;

        // Preenche a estrutura de dados
        data.flowRate = flowRate;
        data.pulseCount = currentPulseCount;

        // Envia os dados brutos para a fila de processamento
        if (xQueueSend(queueRawFlow, &data, 0) != pdTRUE)
        {
            Serial.println("[WARN] Fila RAW do fluxo cheia, leitura descartada!");
        }
    }
}

/* ==== Tarefa: Processamento (se necessário) ==== */
void taskProcessWaterFlow(void *pvParameters)
{
    (void)pvParameters;
    Serial.println("[TASK] 'taskProcessWaterFlow' inicializada.");
    FlowData_t receivedData;

    for (;;)
    {
        if (xQueueReceive(queueRawFlow, &receivedData, portMAX_DELAY) == pdTRUE)
        {
            // Atualmente, apenas repassa os dados.
            // Aqui você poderia adicionar lógicas como:
            // - Calcular o volume total de água
            // - Filtrar ruídos (ex: se flowRate < 0.1, considerar 0)
            
            if (xQueueSend(queueProcessedFlow, &receivedData, 0) != pdTRUE)
            {
                Serial.println("[WARN] Fila PROCESSED do fluxo cheia!");
            }
        }
    }
}

/* ==== Tarefa: Envio para a API ==== */
void taskPostWaterFlow(void *pvParameters)
{
    (void)pvParameters;
    Serial.println("[TASK] 'taskPostWaterFlow' inicializada.");
    FlowData_t data;

    for (;;)
    {
        if (xQueueReceive(queueProcessedFlow, &data, portMAX_DELAY) == pdTRUE)
        {
            if (WiFi.status() != WL_CONNECTED)
            {
                Serial.println("[WARN] Wi-Fi desconectado, aguardando para enviar dados de fluxo...");
            }

            if (!postWaterFlowToAPI(data))
            {
                Serial.println("[ERRO] Falha ao enviar dados de fluxo para a API.");
            }
        }
    }
}

/* ==== Função de Envio HTTP POST ==== */
bool postWaterFlowToAPI(const FlowData_t &data)
{
    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("[ERRO] Sem conexão Wi-Fi, abortando POST do fluxo.");
        return false;
    }

    HTTPClient http;
    String url = String(API_URL) + "fluxo"; // Endpoint da API para o fluxo
    http.begin(url);
    http.addHeader("Content-Type", "application/json");

    // Monta o JSON
    String json = "{";
    json += "\"device_id\":\"dev_0002\",";
    json += "\"descricao\":\"fluxo_agua\",";
    json += "\"taxa_fluxo\":" + String(data.flowRate, 2); // Envia com 2 casas decimais
    json += "}";

    int httpResponseCode = http.POST(json);

    if (httpResponseCode > 0)
    {
        Serial.printf("[POST] Fluxo enviado (%d): %s\n", httpResponseCode, json.c_str());
    }
    else
    {
        Serial.printf("[POST ERRO FLUXO] Código: %d\n", httpResponseCode);
        http.end();
        return false;
    }

    http.end();
    return true;
}