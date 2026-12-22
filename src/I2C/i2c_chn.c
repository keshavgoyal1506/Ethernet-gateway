/*
 * i2c_chn.c  -  I2C channel driver (Phase 1, HAL)
 * Format : src/common/chn_driver.h  (one function: poll)
 * Sensor : MAX30100 or MAX30102 pulse sensor, I2C address 0x57.
 *          The chip is detected automatically.
 * CubeMX : I2C1, Standard Mode 100 kHz.
 *
 * poll() returns
 *   data = NULL, len = 0 : nothing new this time
 *   otherwise            : len = 8 x (number of samples), max 16 samples.
 *                          Each sample = IR (4 bytes) then RED (4 bytes),
 *                          low byte first. The caller must free(data).
 * These are raw light readings, not heart rate or SpO2.
 */
#include "main.h"
#include "chn_driver.h"
#include <stdlib.h>

extern I2C_HandleTypeDef hi2c1;

#define SENSOR_ADDR     (0x57u << 1)   /* HAL wants the address shifted left   */
#define REG_PART_ID     0xFFu
#define ID_MAX30100     0x11u
#define ID_MAX30102     0x15u
#define MODE_RESET      0x40u
#define MODE_SPO2       0x03u          /* red + IR                             */

#define READ_EVERY_MS   40u            /* about 2 new samples each time        */
#define RETRY_MS        500u           /* wait before looking for sensor again */
#define NO_DATA_MS      1000u          /* silent this long: set it up again    */
#define MAX_SAMPLES     16u
#define TIMEOUT_MS      20u

/* Watch these in STM32CubeIDE -> Live Expressions */
volatile uint8_t  i2c_dbg_id;          /* 0x11 = MAX30100, 0x15 = MAX30102     */
volatile uint32_t i2c_dbg_ir;          /* last IR reading                      */
volatile uint32_t i2c_dbg_red;         /* last RED reading                     */
volatile uint32_t i2c_dbg_samples;     /* total samples received               */
volatile uint32_t i2c_dbg_errors;      /* failed attempts                      */
volatile uint32_t i2c_dbg_hal_error;   /* HAL code of the last failure         */

static enum { FIND, SETUP, READ } state = FIND;
static uint32_t next_ms;               /* when to do the next action           */
static uint32_t last_data_ms;

static int write_reg(uint8_t reg, uint8_t value)
{
    return HAL_I2C_Mem_Write(&hi2c1, SENSOR_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
                             &value, 1, TIMEOUT_MS) == HAL_OK;
}

static int read_regs(uint8_t reg, uint8_t *buf, uint16_t len)
{
    return HAL_I2C_Mem_Read(&hi2c1, SENSOR_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
                            buf, len, TIMEOUT_MS) == HAL_OK;
}

/* Something failed: remember why, restart the I2C block, try again later. */
static void fail(uint32_t now)
{
    i2c_dbg_errors++;
    i2c_dbg_hal_error = HAL_I2C_GetError(&hi2c1);
    HAL_I2C_DeInit(&hi2c1);
    HAL_I2C_Init(&hi2c1);
    state = FIND;
    next_ms = now + RETRY_MS;
}

/* Ask "who are you?" and then reset the chip. */
static void find_sensor(uint32_t now)
{
    uint8_t id = 0;
    int ok = read_regs(REG_PART_ID, &id, 1);

    i2c_dbg_id = id;
    if (ok && id == ID_MAX30100) {
        ok = write_reg(0x06, MODE_RESET);
    } else if (ok && id == ID_MAX30102) {
        ok = write_reg(0x09, MODE_RESET);
    } else {
        ok = 0;
    }

    if (!ok) {
        fail(now);
        return;
    }
    state = SETUP;
    next_ms = now + 10u;               /* give the reset time to finish        */
}

static void setup_sensor(uint32_t now)
{
    uint8_t mode_reg = (i2c_dbg_id == ID_MAX30100) ? 0x06 : 0x09;
    uint8_t mode = 0;
    int ok;

    if (i2c_dbg_id == ID_MAX30100) {
        ok = write_reg(0x07, 0x43)     /* 16-bit, 50 samples/s, 1600 us        */
          && write_reg(0x09, 0x88)     /* red and IR LED current 27 mA         */
          && write_reg(0x02, 0) && write_reg(0x03, 0) && write_reg(0x04, 0);
    } else {
        ok = write_reg(0x08, 0x10)     /* no averaging, FIFO rollover on       */
          && write_reg(0x0A, 0x23)     /* 4096 nA range, 50 samples/s, 18-bit  */
          && write_reg(0x0C, 0x24)     /* red LED about 7 mA                   */
          && write_reg(0x0D, 0x24)     /* IR LED about 7 mA                    */
          && write_reg(0x04, 0) && write_reg(0x05, 0) && write_reg(0x06, 0);
    }
    ok = ok && write_reg(mode_reg, MODE_SPO2)          /* start measuring      */
            && read_regs(mode_reg, &mode, 1) && mode == MODE_SPO2;

    if (!ok) {
        fail(now);
        return;
    }
    state = READ;
    last_data_ms = now;
    next_ms = now + READ_EVERY_MS;
}

static void put_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

/* Read every sample waiting in the sensor's FIFO and build one message. */
static chn_rx_msg read_samples(uint32_t now)
{
    chn_rx_msg msg = { .channel = CHANNEL_ID_I2C, .data = NULL, .len = 0 };
    int is_100 = (i2c_dbg_id == ID_MAX30100);
    uint8_t depth = is_100 ? 16u : 32u;             /* FIFO size in samples    */
    uint8_t size  = is_100 ? 4u  : 6u;              /* bytes per sample        */
    uint8_t ptr[3];                                 /* write, overflow, read   */
    uint8_t raw[MAX_SAMPLES * 6u];

    next_ms = now + READ_EVERY_MS;

    if (!read_regs(is_100 ? 0x02 : 0x04, ptr, 3)) {
        fail(now);
        return msg;
    }

    uint8_t count = (uint8_t)(ptr[0] - ptr[2]) & (depth - 1u);
    if (count == 0 && ptr[1] != 0) {
        count = depth;                              /* FIFO is completely full */
    }
    if (count == 0) {
        if (now - last_data_ms >= NO_DATA_MS) {
            state = FIND;                           /* sensor lost its settings */
        }
        return msg;
    }
    if (count > MAX_SAMPLES) {
        count = MAX_SAMPLES;
    }

    uint8_t *out = malloc(count * 8u);
    if (out == NULL) {
        return msg;
    }
    if (!read_regs(is_100 ? 0x05 : 0x07, raw, (uint16_t)(count * size))) {
        free(out);
        fail(now);
        return msg;
    }

    for (uint8_t i = 0; i < count; i++) {
        const uint8_t *s = &raw[i * size];
        uint32_t ir, red;

        if (is_100) {                               /* IR first, 16-bit        */
            ir  = ((uint32_t)s[0] << 8) | s[1];
            red = ((uint32_t)s[2] << 8) | s[3];
        } else {                                    /* RED first, 18-bit       */
            red = (((uint32_t)s[0] << 16) | ((uint32_t)s[1] << 8) | s[2]) & 0x3FFFFu;
            ir  = (((uint32_t)s[3] << 16) | ((uint32_t)s[4] << 8) | s[5]) & 0x3FFFFu;
        }
        put_u32(&out[i * 8u], ir);
        put_u32(&out[i * 8u + 4u], red);
        i2c_dbg_ir = ir;
        i2c_dbg_red = red;
    }

    i2c_dbg_samples += count;
    last_data_ms = now;
    msg.data = out;
    msg.len = (uint16_t)(count * 8u);
    return msg;
}

static chn_rx_msg i2c_poll(void)
{
    chn_rx_msg nothing = { .channel = CHANNEL_ID_I2C, .data = NULL, .len = 0 };
    uint32_t now = HAL_GetTick();

    if ((int32_t)(now - next_ms) < 0) {
        return nothing;                             /* not time yet            */
    }
    if (state == FIND) {
        find_sensor(now);
    } else if (state == SETUP) {
        setup_sensor(now);
    } else {
        return read_samples(now);
    }
    return nothing;
}

chn_driver_t i2c_driver = {
    .poll = i2c_poll,
};
