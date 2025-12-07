#include <Arduino.h>
#include <WiFi.h>

extern "C" {
  #include "params.h"
  #include "indcpa.h"
  #include "randombytes.h"
  #include "cpapke.h"
}

const int NUM_TRACES = 3000;
const int MSG_BYTES = 32;

// The "Real Secret" (From your ESP-IDF Output)
// This is the FIXED target we are trying to guess.
static uint8_t g_msg_real[32] = {
  0x62, 0xDC, 0x22, 0xD5, 0x11, 0x52, 0x0E, 0xC4,
  0xD3, 0x49, 0x01, 0x64, 0x20, 0x53, 0xE4, 0xAA,
  0xFF, 0x01, 0xB4, 0x1A, 0xBC, 0x43, 0x7E, 0x8E,
  0xC8, 0x6F, 0xFC, 0xDE, 0x89, 0x7F, 0xFB, 0xBC
};

static uint8_t g_pk[KYBER_INDCPA_PUBLICKEYBYTES];
static uint8_t g_sk[KYBER_INDCPA_SECRETKEYBYTES];
static uint8_t *g_ct;

static void CryptoTask(void *pv) {
  vTaskDelay(pdMS_TO_TICKS(1000));
  
  uint8_t coins[KYBER_SYMBYTES];
  randombytes(coins, sizeof(coins));
  indcpa_keypair_derand(g_pk, g_sk, coins);
  g_ct = (uint8_t*)malloc(kyber_cpapke_ciphertext_len(MSG_BYTES));

  // --- REVEAL GROUND TRUTH (For verification only) ---
  // 0x62 is 0110 0010. The last bit (Bit 0) is 0.
  Serial.printf(">>> REAL SECRET FIRST BYTE: 0x%02X\n", g_msg_real[0]);
  Serial.printf(">>> REAL SECRET FIRST BIT:  %d\n", g_msg_real[0] & 1);

  Serial.println("--- START MEASURE REAL ---");
  vTaskDelay(100);

  for (int i = 0; i < NUM_TRACES; i++) {
    int64_t t0 = esp_timer_get_time();
    // Encrypt the FIXED Real Secret (No modifications)
    (void)kyber_cpapke_encrypt_blocks(g_ct, g_msg_real, MSG_BYTES, g_pk);
    int64_t t1 = esp_timer_get_time();
    
    Serial.printf("T_REAL:%lld\n", (t1 - t0));
    if (i % 100 == 0) vTaskDelay(1);
  }

  free(g_ct);
  Serial.println("--- COMPLETE ---");
  vTaskDelete(NULL);
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_OFF);
  xTaskCreatePinnedToCore(CryptoTask, "CryptoTask", 24576, nullptr, 2, nullptr, 0);
}

void loop() { delay(1000); }