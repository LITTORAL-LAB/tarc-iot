#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
/* ==== Configuração Wi-Fi ==== */
#define WIFI_SSID "LITTORAL"
#define WIFI_PASS "12345678"


/* ==== Protótipos ==== */
void initWiFi();