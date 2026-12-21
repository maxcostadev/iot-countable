// Copie para include/config.h e ajuste. O config.h fica fora do git.
#pragma once

// --- Identidade e portal ---
#define DEVICE_ID "partida-01"                 // 1 a 24 caracteres: a-z, 0-9 e -
#define AP_PASSWORD "troque-esta-senha"        // rede propria <DEVICE_ID>-setup (8 a 63)
#define PORTAL_USER "admin"
#define PORTAL_PASSWORD "troque-esta-senha"    // login da pagina (8 a 63)

// --- API ---
#define API_BASE_URL "https://api.example.com"  // obrigatorio https://
#define API_DEVICE_KEY_PLACEHOLDER "TROQUE-PELO-TOKEN"
#define API_DEVICE_KEY API_DEVICE_KEY_PLACEHOLDER  // enviado no header X-Device-Key
// CA raiz do servidor da API, em PEM
#define API_ROOT_CA \
    "-----BEGIN CERTIFICATE-----\n" \
    "COLE-AQUI-A-CA-RAIZ\n" \
    "-----END CERTIFICATE-----\n"

// --- LoRa e contagem ---
#define NETWORK_ID 1                 // 1 a 65535, igual nas duas placas
#define TRIP_TIMEOUT_MS 20000
#define GROUP_WINDOW_MS 3000
#define BEAM_DEBOUNCE_MS 50
#define RFID_TX_POWER_DBM 26         // 15 a 26
#define RFID_WINDOW_MS 2000          // 500 a 5000: tags lidas antes e depois do corte
#define MAX_QUEUED_TRIPS 10000

// --- Pinos ---
#define PIN_LORA_SCK 18
#define PIN_LORA_MISO 19
#define PIN_LORA_MOSI 23
#define PIN_LORA_NSS 32
#define PIN_LORA_RST 15
#define PIN_LORA_DIO0 39
#define PIN_BEAM 34                  // pull-up externo de 10 kOhm
#define PIN_RTC_SDA 21
#define PIN_RTC_SCL 22
#define PIN_R200_RX 13
#define PIN_R200_TX 14
#define PIN_MODEM_POWER 12           // fixo em LOW
#define PIN_BOOT_BUTTON 0
