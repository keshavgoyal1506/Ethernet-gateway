#include "lwip_tx_poll_test.h"
...
MX_LWIP_Init();
lwip_tx_test_init();           /* once */

while (1)
{
    MX_LWIP_Process();         /* keep lwIP alive: input + timers (+ link check, see above) */
    lwip_tx_test_poll();       /* sends one datagram per second, never blocks */
}