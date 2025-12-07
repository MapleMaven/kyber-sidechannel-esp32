#include <Arduino.h>
#include <WiFi.h>

extern "C" {
  #include "params.h"
  #include "indcpa.h"
  #include "randombytes.h"
  #include "cpapke.h"
}

// Higher trace count is needed for Random Profiling to average out noise
const int NUM_TRACES = 3000; 
const int MSG_BYTES = 32;

static uint8_t g_pk[KYBER_INDCPA_PUBLICKEYBYTES];
static uint8_t g_sk[KYBER_INDCPA_SECRETKEYBYTES];
static uint8_t *g_ct;
static uint8_t g_msg[MSG_BYTES]; 

static void CryptoTask(void *pv) {
  vTaskDelay(pdMS_TO_TICKS(1000));
  
  // Setup Keys
  uint8_t coins[KYBER_SYMBYTES];
  randombytes(coins, sizeof(coins));
  indcpa_keypair_derand(g_pk, g_sk, coins);
  g_ct = (uint8_t*)malloc(kyber_cpapke_ciphertext_len(MSG_BYTES));

  Serial.println("--- START RANDOM PROFILE ZERO ---");
  vTaskDelay(100);

  for (int i = 0; i < NUM_TRACES; i++) {
    // 1. Generate NEW random data (The "Noise" to be averaged out)
    randombytes(g_msg, MSG_BYTES);
    
    // 2. Force Bit 0 to a fixed value (The "Signal")
    // CHOOSE ONE: Uncomment the line you want to use
    
    g_msg[0] = g_msg[0] & 0xFE;  // Option A: Force bit 0 = 0 (clear bit)
    // g_msg[0] = g_msg[0] | 0x01;  // Option B: Force bit 0 = 1 (set bit)
    
    // For differential analysis: Run once with Option A, save data,
    // then switch to Option B, re-upload, and save separate data file

    // 3. Measure
    int64_t t0 = esp_timer_get_time();
    (void)kyber_cpapke_encrypt_blocks(g_ct, g_msg, MSG_BYTES, g_pk);
    int64_t t1 = esp_timer_get_time();
    
    Serial.printf("T0:%lld\n", (t1 - t0));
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