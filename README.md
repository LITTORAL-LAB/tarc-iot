# R2D2 - Sistema de Monitoramento IoT com ESP32

Sistema de monitoramento ambiental e de recursos hídricos utilizando ESP32 (Heltec WiFi LoRa 32 V2) com FreeRTOS para gerenciamento de múltiplos sensores.

## 📋 Descrição

Este projeto implementa um sistema de coleta de dados ambientais utilizando diversos sensores conectados a um microcontrolador ESP32. Os dados são processados e enviados via WiFi para uma API REST, utilizando arquitetura baseada em tarefas (FreeRTOS) para operação concorrente e eficiente.

O sistema é projetado para monitoramento contínuo de:
- Temperatura e umidade do ar
- Qualidade do ar (gases)
- Umidade do solo
- Fluxo de água

## 🔧 Hardware

### Placa Principal
- **Heltec WiFi LoRa 32 (V2)**
  - Microcontrolador: ESP32
  - WiFi integrado
  - LoRa (opcional)

### Sensores Suportados

| Sensor | Descrição | Tipo |
|--------|-----------|------|
| **DHT11** | Temperatura e umidade do ar | Digital |
| **MQ-135** | Qualidade do ar (gases) | Analógico |
| **Sensor de Umidade do Solo** | Medição de umidade do solo | Analógico |
| **Sensor de Fluxo de Água** | Medição de vazão de água | Digital (pulsos) |

### Pinagem

| Sensor | Pino GPIO | Descrição |
|--------|-----------|-----------|
| DHT11 | GPIO_NUM_15 | Temperatura/Umidade |
| MQ-135 | GPIO_NUM_32 | Qualidade do ar |
| Umidade Solo | GPIO_NUM_33 | Leitura analógica |
| Fluxo Água | GPIO_NUM_32* | Contador (interrupção) |

> ⚠️ **Nota Importante**: O arquivo `include/water_flow.h` indica que o GPIO 32 **não deve ser usado** para o sensor de fluxo, pois conflita com o MQ-135. Ajuste conforme seu hardware.

## 🛠️ Software

### Dependências

- **PlatformIO**: Gerenciador de build e dependências
- **Framework**: Arduino para ESP32
- **Bibliotecas**:
  - [DHTesp](https://github.com/beegee-tokyo/DHTesp) - Leitura do DHT11
  - HTTPClient (nativo ESP32)
  - WiFi (nativo ESP32)
  - FreeRTOS (nativo ESP32)

### Estrutura do Projeto

```
r2d2/
├── include/           # Arquivos de cabeçalho (.h)
│   ├── api.h         # Configuração da API
│   ├── connect.h     # Configuração WiFi
│   ├── dht11.h       # Sensor DHT11
│   ├── mq135.h       # Sensor MQ-135
│   ├── soil.h        # Sensor de umidade do solo
│   └── water_flow.h  # Sensor de fluxo de água
├── src/              # Código-fonte (.cpp)
│   ├── main.cpp      # Arquivo principal
│   ├── connect.cpp   # Implementação WiFi
│   ├── dht11.cpp     # Implementação DHT11
│   ├── mq135.cpp     # Implementação MQ-135
│   ├── soil.cpp      # Implementação sensor solo
│   └── water-flow.cpp # Implementação sensor fluxo
├── test/             # Testes (se houver)
├── platformio.ini    # Configuração PlatformIO
└── README.md         # Este arquivo
```

## ⚙️ Configuração

### 1. Configurar WiFi

Edite o arquivo `include/connect.h`:

```cpp
#define WIFI_SSID "SEU_WIFI_SSID"
#define WIFI_PASS "SUA_SENHA"
```

### 2. Configurar API

Edite o arquivo `include/api.h`:

```cpp
#define API_URL "http://<IP_ADDRESS>:8001/"
```

Substitua `<IP_ADDRESS>` pelo endereço IP do seu servidor.

### 3. Ajustar Pinagem (se necessário)

Cada sensor tem sua configuração de pino nos respectivos arquivos de cabeçalho:
- `include/dht11.h` - DHT_PIN
- `include/mq135.h` - MQ135_PIN
- `include/soil.h` - HUMIDITY_SENSOR_PIN
- `include/water_flow.h` - FLOW_SENSOR_PIN

## 🚀 Como Usar

### Pré-requisitos

1. Instalar [PlatformIO](https://platformio.org/install)
2. Instalar extensão PlatformIO no VS Code (recomendado) ou usar CLI

### Compilar e Fazer Upload

1. Clone o repositório:
```bash
git clone <url-do-repositorio>
cd r2d2
```

2. Abra o projeto no PlatformIO:
```bash
pio run
```

3. Faça upload para a placa:
```bash
pio run --target upload
```

4. Monitore a saída serial:
```bash
pio device monitor
```

Ou use o botão "Upload and Monitor" no PlatformIO.

## 🏗️ Arquitetura

O projeto utiliza **FreeRTOS** para gerenciar múltiplas tarefas concorrentes. Cada sensor possui três tarefas principais:

1. **Leitura (Read)**: Lê dados do sensor em intervalos regulares
2. **Processamento (Process)**: Processa e valida os dados lidos
3. **Envio (Post)**: Envia os dados processados para a API via HTTP POST

### Tarefas por Sensor

#### Sensor de Fluxo de Água (Ativo)
- `taskReadWaterFlow`: Lê pulsos do sensor
- `taskProcessWaterFlow`: Calcula taxa de fluxo
- `taskPostWaterFlow`: Envia dados para API

#### DHT11 (Comentado)
- `taskReadDHT11`: Lê temperatura e umidade
- `taskProcessDHT11`: Processa dados
- `taskPostDHT11`: Envia para API

#### MQ-135 (Comentado)
- `taskReadMQ135`: Lê qualidade do ar
- `taskProcessMQ135`: Processa dados
- `taskPostMQ135`: Envia para API

#### Sensor de Umidade do Solo (Comentado)
- `taskReadHumidity`: Lê umidade do solo
- `taskProcessHumidity`: Processa dados
- `taskPostHumidity`: Envia para API

> **Nota**: No `main.cpp`, apenas o sensor de fluxo de água está ativo. Para ativar outros sensores, descomente as respectivas inicializações e tarefas.

## 📡 API

O sistema envia dados via HTTP POST para a API configurada. Cada sensor envia seus dados em formato JSON.

### Formato de Dados

#### Sensor de Fluxo de Água
```json
{
  "flowRate": 2.5,
  "pulseCount": 100
}
```

#### DHT11
```json
{
  "temperature": 25.5,
  "humidity": 60.0
}
```

#### MQ-135
```json
{
  "gas": 450
}
```

#### Sensor de Umidade do Solo
```json
{
  "humidity": 75.5
}
```

## 🔍 Monitoramento

O sistema imprime logs na porta serial (115200 baud):

```
[INIT] Sistema iniciado.
[WiFi] Conectando...
[WiFi] Conectado!
[WaterFlow] Inicializado
...
```

## 🐛 Troubleshooting

### WiFi não conecta
- Verifique SSID e senha em `include/connect.h`
- Verifique se o WiFi está no alcance
- Verifique logs na serial

### Sensor não lê dados
- Verifique a pinagem
- Verifique conexões físicas
- Verifique se o sensor está alimentado corretamente

### API não recebe dados
- Verifique a URL da API em `include/api.h`
- Verifique se o servidor está rodando
- Verifique logs na serial para erros HTTP
# tarc-iot
