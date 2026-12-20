# Usage instructions for common files
## chn_driver.h
To be included by both the channel implementation code and superloop/RTOS task creator.
Example code for channel implementation
```c
#define UART_MSG_SIZE 64
#include "stm32f4xx_hal_uart.h"
#include "chn_driver.h"

extern UART_HandleTypeDef huart2;

chn_rx_msg uart_poll(void) {
    uint8_t *buff = malloc(UART_MSG_SIZE);
    if (!buff) {
        return (chn_rx_msg){ .channel = CHANNEL_ID_UART, .data = NULL, .len = 0 };
    }

    HAL_StatusTypeDef status = HAL_UART_Receive(&huart2, buff, UART_MSG_SIZE, 10);
    if (status != HAL_OK) {
        free(buff);
        return (chn_rx_msg){ .channel = CHANNEL_ID_UART, .data = NULL, .len = 0 };
    }

    return (chn_rx_msg){
        .channel = CHANNEL_ID_UART,
        .data = buff,
        .len = UART_MSG_SIZE,
    };
}

chn_driver_t uart_driver = {
    .poll = uart_poll,
};

```

in main loop/RTOS for unit testing

```c
#include "chn_driver.h"

UART_HandleTypeDef huart2;
extern chn_driver_t uart_driver

int main(){
    MX_USART2_UART_Init();
    chn_rx_msg current_msg = uart_driver.poll();
    // Now process the msg
}
