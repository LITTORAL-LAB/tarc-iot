#include <Arduino.h>
#include <DHTesp.h>

#include <dht11.h>

#include <api.h>
#include <connect.h>


/* ==== Objetos e Filas ==== */
QueueHandle_t queueRawDHT;
QueueHandle_t queueProcessedDHT;
DHTesp dht;

#define READ_INTERVAL_MS 1000 * 30 // Intervalo de leitura

/* ==== Inicialização ==== */
void initDHT11()
{
    dht.setup(DHT_PIN, DHTesp::DHT11);
    queueRawDHT = xQueueCreate(QUEUE_SIZE_DHT11, sizeof(DHTData_t));
    queueProcessedDHT = xQueueCreate(QUEUE_SIZE_DHT11, sizeof(DHTData_t));

    if (queueRawDHT == NULL || queueProcessedDHT == NULL)
    {
        Serial.println("[ERRO] Falha ao criar filas DHT11!");
        while (1)
            ;
    }

    Serial.println("[INIT] DHT11 inicializado com sucesso!");
}

/* ==== Leitura do sensor ==== */
DHTData_t readDHT11Raw()
{
    DHTData_t data;
    TempAndHumidity values = dht.getTempAndHumidity();

    if (isnan(values.temperature) || isnan(values.humidity))
    {
        Serial.println("[WARN] Falha na leitura do DHT11!");
    }
    else
    {
        data.temperature = values.temperature;
        data.humidity = values.humidity;
    }

    return data;
}

/* ==== Tarefa: leitura do sensor ==== */
void taskReadDHT11(void *pvParameters)
{
    (void)pvParameters;
    Serial.println("[TASK] 'taskReadDHT11' inicializada.");

    for (;;)
    {
        DHTData_t data = readDHT11Raw();

        if (xQueueSend(queueRawDHT, &data, 0) != pdTRUE)
        {
            Serial.println("[WARN] Fila RAW DHT11 cheia, leitura descartada!");
        }

        vTaskDelay(pdMS_TO_TICKS(READ_INTERVAL_MS));
    }
}

/* ==== Tarefa: processamento ==== */
void taskProcessDHT11(void *pvParameters)
{
    (void)pvParameters;
    Serial.println("[TASK] 'taskProcessDHT11' inicializada.");
    DHTData_t receivedData;

    for (;;)
    {
        if (xQueueReceive(queueRawDHT, &receivedData, portMAX_DELAY) == pdTRUE)
        {
            // Exemplo de processamento simples: validação
            if (receivedData.temperature >= -40 && receivedData.temperature <= 80)
            {
                if (xQueueSend(queueProcessedDHT, &receivedData, 0) != pdTRUE)
                {
                    Serial.println("[WARN] Fila PROCESSED DHT11 cheia!");
                }
            }
            else
            {
                Serial.println("[WARN] Leitura inválida do DHT11 descartada!");
            }
        }
    }
}

/* ==== Tarefa: envio dos dados para API ==== */
void taskPostDHT11(void *pvParameters)
{
    (void)pvParameters;
    Serial.println("[TASK] 'taskPostDHT11' inicializada.");
    DHTData_t data;

    for (;;)
    {
        if (xQueueReceive(queueProcessedDHT, &data, portMAX_DELAY) == pdTRUE)
        {
            if (WiFi.status() != WL_CONNECTED)
            {
                Serial.println("[WARN] Wi-Fi desconectado, tentando reconectar...");
            }

            if (!postDHT11ToAPI(data))
            {
                Serial.println("[ERRO] Falha ao enviar dados DHT11 para API.");
            }
        }
    }
}

/* ==== Envio via HTTP POST ==== */
bool postDHT11ToAPI(const DHTData_t &data)
{
    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("[ERRO] Sem conexão Wi-Fi, abortando POST DHT11.");
        return false;
    }

    HTTPClient http;
    bool success = true;

    // --- Envia TEMPERATURA ---
    {
        String urlTemp = String(API_URL) + "temperatura";
        http.begin(urlTemp);
        http.addHeader("Content-Type", "application/json");

        String jsonTemp = "{";
        jsonTemp += "\"device_id\":\"dev_0002\",";
        jsonTemp += "\"descricao\":\"dht11\",";
        jsonTemp += "\"temperatura\":" + String(data.temperature, 2);
        jsonTemp += "}";

        int httpResponseCode = http.POST(jsonTemp);

        if (httpResponseCode > 0)
        {
            Serial.printf("[POST] Temperatura enviada (%d): %s\n", httpResponseCode, jsonTemp.c_str());
        }
        else
        {
            Serial.printf("[POST ERRO] Temperatura Código: %d\n", httpResponseCode);
            success = false;
        }

        http.end();
    }

    // --- Envia UMIDADE ---
    {
        HTTPClient http2;
        String urlHum = String(API_URL) + "umidade";
        http2.begin(urlHum);
        http2.addHeader("Content-Type", "application/json");

        String jsonHum = "{";
        jsonHum += "\"device_id\":\"dev_0002\",";
        jsonHum += "\"descricao\":\"dht11\",";
        jsonHum += "\"umidade\":" + String(data.humidity, 2);
        jsonHum += "}";

        int httpResponseCode = http2.POST(jsonHum);

        if (httpResponseCode > 0)
        {
            Serial.printf("[POST] Umidade enviada (%d): %s\n", httpResponseCode, jsonHum.c_str());
        }
        else
        {
            Serial.printf("[POST ERRO] Umidade Código: %d\n", httpResponseCode);
            success = false;
        }

        http2.end();
    }

    return success;
}

