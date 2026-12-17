// Copie para include/config.h e ajuste. O config.h fica fora do git.
#pragma once

// --- Identidade e portal ---
#define DEVICE_ID "chegada-01"                 // 1 a 24 caracteres: a-z, 0-9 e -
#define AP_PASSWORD "troque-esta-senha"        // rede propria <DEVICE_ID>-setup (8 a 63)
#define PORTAL_USER "admin"
#define PORTAL_PASSWORD "troque-esta-senha"    // login da pagina (8 a 63)

// --- LoRa e contagem ---
#define NETWORK_ID 1                 // 1 a 65535, igual nas duas placas
#define TRIP_TIMEOUT_MS 20000
#define GROUP_WINDOW_MS 3000
#define BEAM_DEBOUNCE_MS 50

// --- Pinos ---
#define PIN_LORA_SCK 18
#define PIN_LORA_MISO 19
#define PIN_LORA_MOSI 23
#define PIN_LORA_NSS 32
#define PIN_LORA_RST 15
#define PIN_LORA_DIO0 39
#define PIN_BEAM 34                  // pull-up externo de 10 kOhm
#define PIN_BOOT_BUTTON 0
