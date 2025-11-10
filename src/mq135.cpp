#include <Arduino.h>

#include <mq135.h>

#include <api.h>
#include <connect.h>

#define READ_INTERVAL_MS 1000 * 2

/* ==== Filas ==== */
QueueHandle_t queueRaw;
QueueHandle_t queueProcessed;

void initMQ135()
{
    queueRaw = xQueueCreate(QUEUE_SIZE_MQ135, sizeof(MQ135Data_t));
    queueProcessed = xQueueCreate(QUEUE_SIZE_MQ135, sizeof(MQ135Data_t));

    if (queueRaw == NULL || queueProcessed == NULL)
    {
        Serial.println("[ERRO] Falha ao criar filas MQ135!");
        while (1)
            ;
    }
}

// --- Tarefa: leitura do sensor ---
void taskReadMQ135(void *pvParameters)
{
    (void)pvParameters;
    Serial.println("[TASK] 'taskReadMQ135' inicializada.");

    for (;;)
    {
        MQ135Data_t data;
        data.gas = readMQ135Raw();

        if (xQueueSend(queueRaw, &data, 0) != pdTRUE)
        {
            Serial.println("[WARN] Fila RAW cheia, leitura descartada!");
        }

        vTaskDelay(pdMS_TO_TICKS(READ_INTERVAL_MS));
    }
}

// --- Tarefa: processamento do sinal ---
void taskProcessMQ135(void *pvParameters)
{
    (void)pvParameters;
    Serial.println("[TASK] 'taskProcessMQ135' inicializada.");
    MQ135Data_t receivedData;

    for (;;)
    {
        if (xQueueReceive(queueRaw, &receivedData, portMAX_DELAY) == pdTRUE)
        {
            // Aplicar algum processamento nos dados antes de enviar

            if (xQueueSend(queueProcessed, &receivedData, 0) != pdTRUE)
            {
                Serial.println("[WARN] Fila PROCESSED cheia!");
            }
        }
    }
}

// --- Tarefa: envio dos dados para a API ---
void taskPostMQ135(void *pvParameters)
{
    (void)pvParameters;
    Serial.println("[TASK] 'taskPostMQ135' inicializada.");
    MQ135Data_t data;

    for (;;)
    {
        if (xQueueReceive(queueProcessed, &data, portMAX_DELAY) == pdTRUE)
        {
            if (WiFi.status() != WL_CONNECTED)
            {
                Serial.println("[WARN] Wi-Fi desconectado, tentando reconectar...");
            }

            if (!postToAPI(data))
            {
                Serial.println("[ERRO] Falha ao enviar dados para a API.");
            }
        }
    }
}

// --- Envia os dados via HTTP POST ---
bool postToAPI(const MQ135Data_t &data)
{
    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("[ERRO] Sem conexão Wi-Fi, abortando POST.");
        return false;
    }

    HTTPClient http;
    String url = String(API_URL) + "gas";
    http.begin(url);
    http.addHeader("Content-Type", "application/json");

    String json = "{";
    json += "\"device_id\":\"dev_0002\",";
    json += "\"descricao\":\"mq-135\",";
    json += "\"gas\":" + String(data.gas);
    json += "}";

    int httpResponseCode = http.POST(json);

    if (httpResponseCode > 0)
    {
        Serial.printf("[POST] Enviado (%d): %s\n", httpResponseCode, json.c_str());
    }
    else
    {
        Serial.printf("[POST ERRO] Código: %d\n", httpResponseCode);
        http.end();
        return false;
    }

    http.end();
    return true;
}

// --- Leitura analógica do sensor ---
float readMQ135Raw()
{
    return (float)analogRead(MQ135_PIN);
}
