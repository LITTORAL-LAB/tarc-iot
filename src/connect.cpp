#include <connect.h>

// --- Inicialização do Wi-Fi ---
void initWiFi()
{
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    Serial.printf("[WIFI] Conectando-se a %s", WIFI_SSID);
    uint8_t retryCount = 0;

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
        retryCount++;
        if (retryCount > 20)
        {
            Serial.println("\n[ERRO] Falha ao conectar ao Wi-Fi!");
            return;
        }
    }
    Serial.printf("\n[WIFI] Conectado! IP: %s\n", WiFi.localIP().toString().c_str());
}