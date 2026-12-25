/*
 * uart_chn.c - UART channel (STM32F407, USART2, polling, no DMA, no interrupts)
 *
 * All the logic is inside uart_poll(). There is no init function and no malloc.
 * The first call to uart_poll() prepares the driver by itself.
 *
 * A message is text that ends with '\n'. uart_poll() never blocks:
 *   - returns a message (len > 0) when a complete line has arrived
 *   - returns len = 0 when there is nothing yet
 *
 * The returned data pointer is the driver's own buffer. It is valid only until the
 * next uart_poll() call, so the caller must copy it before polling again.
 *
 * Call uart_poll() very often (a byte arrives every ~87 us at 115200 baud and the
 * UART holds only one byte). Do not use HAL_Delay() in the main loop.
 *
 * ------------------------------------------------------------------
 * STM32 CONFIGURATION (STM32CubeMX / .ioc)
 * ------------------------------------------------------------------
 * Chip          : STM32F407VGT6
 * SYS           : Debug = Serial Wire, Timebase source = SysTick
 * RCC           : High Speed Clock (HSE) = Crystal/Ceramic Resonator
 * Clock         : HSE 8 MHz (must match the crystal on the board; set HSE_VALUE in
 *                 stm32f4xx_hal_conf.h to the same value)
 *                 PLL: /M = 8, xN = 336, /P = 2, /Q = 7
 *                 SYSCLK = HCLK = 168 MHz, APB1 = 42 MHz (/4), APB2 = 84 MHz (/2)
 * USART2        : Mode = Asynchronous
 *                 Baud rate = 115200, Word length = 8 bits, Parity = None, Stop bits = 1
 *                 Data direction = Receive and Transmit, Over sampling = 16 samples
 *                 Hardware flow control = Disable
 * Pins          : PA2 = USART2_TX, PA3 = USART2_RX (alternate function AF7)
 * DMA           : none (no USART2_RX / USART2_TX DMA entries)
 * NVIC          : USART2 global interrupt NOT enabled (polling only)
 * Other UARTs   : disabled (UART4 etc. are not used)
 *
 * main.c must   : call MX_USART2_UART_Init(), declare "extern chn_driver_t uart_driver;"
 *                 and call uart_driver.poll() in the main loop as often as possible.
 *
 * Sender        : text messages ending with '\n', at most UART_MSG_SIZE bytes,
 *                 115200 8N1. Test sender: ESP32 TX2 (GPIO17) -> PA3, GND -> GND.
 */
 
#define UART_MSG_SIZE        64     // longest message in bytes (without the '\n')
#define UART_PARTIAL_MS      50     // half-finished line is dropped after this much silence
 
#include "main.h"
#include "chn_driver.h"
 
extern UART_HandleTypeDef huart2;
 
/* debug counters, watch them in Live Expressions (optional, safe to delete) */
volatile uint32_t uart_dbg_rx_bytes = 0;    // every byte that reached the STM32
volatile uint32_t uart_dbg_errors   = 0;    // overrun / framing / noise / parity errors
volatile uint32_t uart_dbg_timeouts = 0;    // half-finished lines dropped
 
static chn_rx_msg uart_poll(void)
{
    static uint8_t  msg[UART_MSG_SIZE + 1];     // +1 for '\0'
    static uint16_t msg_len      = 0;
    static uint32_t last_byte_ms = 0;
    static bool     started      = false;
    static bool     skipping     = false;       // true while ignoring a bad / partial line
 
    chn_rx_msg nothing = { .channel = CHANNEL_ID_UART, .data = NULL, .len = 0 };
    USART_TypeDef *u = huart2.Instance;
 
    /* first call: clear old flags and start by skipping to the first '\n',
       because we may have started in the middle of a line */
    if (!started) {
        (void)u->SR;
        (void)u->DR;
        last_byte_ms = HAL_GetTick();
        skipping = true;
        started  = true;
        return nothing;
    }
 
    /* read every byte that is waiting */
    while (u->SR & (USART_SR_RXNE | USART_SR_ORE)) {
        uint32_t sr = u->SR;
        uint8_t  b  = (uint8_t)u->DR;           // reading SR then DR clears the error flags
        last_byte_ms = HAL_GetTick();
 
        if (sr & (USART_SR_ORE | USART_SR_FE | USART_SR_NE | USART_SR_PE)) {
            uart_dbg_errors++;                      // a byte may be lost: drop this line
            msg_len  = 0;
            skipping = (b != '\n');
            continue;
        }
        uart_dbg_rx_bytes++;
 
        if (b == '\n') {
            if (skipping) {                     // end of a dropped line
                skipping = false;
                msg_len  = 0;
                continue;
            }
            if (msg_len > 0 && msg[msg_len - 1] == '\r') msg_len--;   // handle "\r\n"
            if (msg_len == 0) continue;                               // ignore empty lines
 
            uint16_t n = msg_len;
            msg[n]  = '\0';
            msg_len = 0;                        // next line starts fresh
            return (chn_rx_msg){ .channel = CHANNEL_ID_UART, .data = msg, .len = n };
        }
 
        if (skipping) continue;
 
        if (msg_len < UART_MSG_SIZE) {
            msg[msg_len++] = b;
        } else {                                // too long: drop it until the next '\n'
            msg_len  = 0;
            skipping = true;
        }
    }
 
    /* sender went quiet in the middle of a line: drop the half line */
    if (msg_len > 0 && (HAL_GetTick() - last_byte_ms) > UART_PARTIAL_MS) {
        msg_len  = 0;
        skipping = true;
        uart_dbg_timeouts++;
    }
    return nothing;
}
 
chn_driver_t uart_driver = {
    .poll = uart_poll,
};
 