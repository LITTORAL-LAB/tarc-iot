#include <Arduino.h>
#include <soil.h>
#include <api.h>
#include <connect.h>


#define READ_INTERVAL_MS 1000 * 5         // Intervalo de leitura em milissegundos (5 segundos)

/* ==== Filas ==== */
QueueHandle_t queueRawHumidity;
QueueHandle_t queueProcessedHumidity;

void initHumidity()
{
    queueRawHumidity = xQueueCreate(QUEUE_SIZE_HUMIDITY, sizeof(HumidityData_t));
    queueProcessedHumidity = xQueueCreate(QUEUE_SIZE_HUMIDITY, sizeof(HumidityData_t));

    if (queueRawHumidity == NULL || queueProcessedHumidity == NULL)
    {
        Serial.println("[ERRO] Falha ao criar filas de umidade!");
        while (1)
            ;
    }
}

// --- Tarefa: leitura do sensor de umidade ---
void taskReadHumidity(void *pvParameters)
{
    (void)pvParameters;
    Serial.println("[TASK] 'taskReadHumidity' inicializada.");

    for (;;)
    {
        HumidityData_t data;
        data.humidity = readHumidityRaw();

        if (xQueueSend(queueRawHumidity, &data, 0) != pdTRUE)
        {
            Serial.println("[WARN] Fila RAW cheia, leitura descartada!");
        }

        vTaskDelay(pdMS_TO_TICKS(READ_INTERVAL_MS));
    }
}

// --- Tarefa: processamento do sinal ---
void taskProcessHumidity(void *pvParameters)
{
    (void)pvParameters;
    Serial.println("[TASK] 'taskProcessHumidity' inicializada.");
    HumidityData_t receivedData;

    for (;;)
    {
        if (xQueueReceive(queueRawHumidity, &receivedData, portMAX_DELAY) == pdTRUE)
        {
            // Aqui podemos adicionar algum processamento se necessário (como calibrar os valores)

            if (xQueueSend(queueProcessedHumidity, &receivedData, 0) != pdTRUE)
            {
                Serial.println("[WARN] Fila PROCESSED cheia!");
            }
        }
    }
}

// --- Tarefa: envio dos dados para a API ---
void taskPostHumidity(void *pvParameters)
{
    (void)pvParameters;
    Serial.println("[TASK] 'taskPostHumidity' inicializada.");
    HumidityData_t data;

    for (;;)
    {
        if (xQueueReceive(queueProcessedHumidity, &data, portMAX_DELAY) == pdTRUE)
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
bool postToAPI(const HumidityData_t &data)
{
    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("[ERRO] Sem conexão Wi-Fi, abortando POST.");
        return false;
    }

    HTTPClient http;
    String url = String(API_URL) + "solo";
    http.begin(url);
    http.addHeader("Content-Type", "application/json");

    String json = "{";
    json += "\"device_id\":\"dev_0002\",";
    json += "\"descricao\":\"sensor_solo\",";
    json += "\"solo\":" + String(data.humidity);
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

// --- Leitura analógica do sensor de umidade ---
float readHumidityRaw()
{
    return (float)analogRead(HUMIDITY_SENSOR_PIN);
}
