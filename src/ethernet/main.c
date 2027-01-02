/* USER CODE BEGIN Includes */
#include "gateway.h"
#include "gw_udp.h"
#include "chn_dummy_driver.h"      /* testing only: remove when the real drivers are ready */
/* USER CODE END Includes */

/* USER CODE BEGIN 2 */
static const chn_driver_t *drivers[4];
drivers[0] = chn_dummy_get_driver(CHANNEL_ID_UART);
drivers[1] = chn_dummy_get_driver(CHANNEL_ID_SPI);
drivers[2] = chn_dummy_get_driver(CHANNEL_ID_I2C);
drivers[3] = chn_dummy_get_driver(CHANNEL_ID_CAN);

gw_udp_init();                     /* after MX_LWIP_Init() */
gateway_init(drivers, 4);
/* USER CODE END 2 */

while (1)
{
    MX_LWIP_Process();             /* keeps lwIP alive: input + timers (+ link check) */
    gateway_poll();                /* poll all drivers, buffer, send */
}