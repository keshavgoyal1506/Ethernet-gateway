#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#include <Arduino.h>
#include "driver/twai.h"

static uint32_t rx_cnt=0, last_rx_id = 0;
static uint32_t t_log = 0;

static bool tx_frame(uint32_t id,bool ext, uint8_t tag){
 twai_message_t m = {0};
 m.identifier = id;
 m.extd = ext ? 1 : 0;
 m.data_length_code = 4;
 m.data[0]=tag;
 return twai_transmit(&m, pdMS_TO_TICKS(10)) == ESP_OK;
}

void setup() {
  Serial.begin(115200);
  twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(GPIO_NUM_21, GPIO_NUM_22, TWAI_MODE_NORMAL);
  g.tx_queue_len = 32;
  g.rx_queue_len=32;
  twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();

  if (twai_driver_install(&g, &t, &f) != ESP_OK || twai_start() != ESP_OK) {
   Serial.println("TWAI init failed");
   while(1) delay(500);
 }
  twai_reconfigure_alerts(TWAI_ALERT_BUS_OFF | TWAI_ALERT_BUS_RECOVERED, NULL);
  Serial.println("[1]=Valid 0x2xx+0x3xx  [2]=Unfiltered+EXT  [r]=Reset RX");
}

void loop() {
    uint32_t a = 0;
  if (twai_read_alerts(&a, 0) == ESP_OK) {
    if (a & TWAI_ALERT_BUS_OFF) twai_initiate_recovery();
  if (a & TWAI_ALERT_BUS_RECOVERED)
        twai_start();
 }

  if (Serial.available()) {
   char c = Serial.read();
    if (c == '1') {
    for (uint32_t i=0; i<10; i++) tx_frame(0x200U + i, false, i);
    for (uint32_t i = 0; i < 10; i++)
      tx_frame(0x300U + i, false, i);
      Serial.println("Sent 10x 0x200..0x209 + 10x 0x300..0x309");
    } else if(c == '2') {
     tx_frame(0x100U, false, 0xAA); // below range
     tx_frame(0x400U, false, 0xBB); // above range
     tx_frame(0x08140000UL, true, 0xCC); // ext id, top 11 bits = 0x205
     Serial.println("Sent 3 unfiltered frames (0x100, 0x400, EXT 0x08140000)");
 } else if (c == 'r') {
   rx_cnt = 0;
   last_rx_id = 0;
   }
  }

 twai_message_t r;
   for (int i = 0; i < 8 && twai_receive(&r, 0) == ESP_OK; i++) {
    rx_cnt++;
    last_rx_id = r.identifier;
 }

   if (millis() - t_log >= 1000) {
    t_log = millis();
     twai_status_info_t st;
    if (twai_get_status_info(&st) == ESP_OK) {
      Serial.printf("rx=%lu last=0x%lX st=%d tec=%lu rec=%lu\n",
      (unsigned long)rx_cnt, (unsigned long)last_rx_id,
      (int)st.state, (unsigned long)st.tx_error_counter,
      (unsigned long)st.rx_error_counter);
  }
   }
}
