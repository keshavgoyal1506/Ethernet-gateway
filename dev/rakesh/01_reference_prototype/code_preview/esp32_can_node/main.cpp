/* ============================================================================
 * REFERENCE CODE ONLY — ESP32 Multi-Rate CAN 500 kbps ECU Simulator
 * Wiring: GPIO 21 -> SN65HVD230 TX | GPIO 22 -> SN65HVD230 RX | 3.3V & GND
 * ============================================================================ */
#include <Arduino.h>
#include "driver/twai.h"

#define CAN_TX_PIN  GPIO_NUM_21
#define CAN_RX_PIN  GPIO_NUM_22
#define BOOT_BTN    0

unsigned long lastMotorMs = 0;
unsigned long lastBmsMs   = 0;
uint16_t motor_rpm = 1000;

void sendCanFrame(uint16_t id, uint8_t dlc, uint8_t *data) {
    twai_message_t msg = {};
    msg.identifier       = id;
    msg.extd             = 0; /* 11-bit Standard ID */
    msg.rtr              = 0; /* Data Frame         */
    msg.data_length_code = dlc;
    memcpy(msg.data, data, dlc);
    twai_transmit(&msg, pdMS_TO_TICKS(5));
}

void setup() {
    Serial.begin(115200);
    pinMode(BOOT_BTN, INPUT_PULLUP);

    twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT(CAN_TX_PIN, CAN_RX_PIN, TWAI_MODE_NORMAL);
    twai_timing_config_t  t_config = TWAI_TIMING_CONFIG_500KBITS();
    twai_filter_config_t  f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    if (twai_driver_install(&g_config, &t_config, &f_config) == ESP_OK && twai_start() == ESP_OK) {
        Serial.println("ESP32 Multi-Rate CAN ECU Started @ 500 kbps!");
    } else {
        Serial.println("ERROR: TWAI Init Failed!");
        while (1);
    }
}

void loop() {
    unsigned long now = millis();

    /* 1. FAST SIGNAL: Motor RPM & Torque every 10 ms (100 Hz) -> ID 0x101 */
    if (now - lastMotorMs >= 10) {
        lastMotorMs = now;
        motor_rpm += 25;
        if (motor_rpm > 6000) motor_rpm = 1000;
        uint16_t torque = 180;

        uint8_t data[4] = {
            (uint8_t)(motor_rpm & 0xFF), (uint8_t)(motor_rpm >> 8),
            (uint8_t)(torque & 0xFF),    (uint8_t)(torque >> 8)
        };
        sendCanFrame(0x101, 4, data);
    }

    /* 2. SLOW SIGNAL: BMS Voltage (48.20V) & Temp (34C) every 100 ms (10 Hz) -> ID 0x205 */
    if (now - lastBmsMs >= 100) {
        lastBmsMs = now;
        uint16_t volt_cv = 4820;
        uint16_t temp_c  = 34;

        uint8_t data[4] = {
            (uint8_t)(volt_cv & 0xFF), (uint8_t)(volt_cv >> 8),
            (uint8_t)(temp_c & 0xFF),  (uint8_t)(temp_c >> 8)
        };
        sendCanFrame(0x205, 4, data);
    }

    /* 3. VIP URGENT SIGNAL: Press ESP32 BOOT button -> Emergency Brake ID 0x050 */
    if (digitalRead(BOOT_BTN) == LOW) {
        uint8_t fault[2] = { 0xFF, 0x01 };
        sendCanFrame(0x050, 2, fault);
        delay(200);
    }
}