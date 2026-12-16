#include "lwip/sys.h"
#include "stm32f7xx_hal.h"

u32_t sys_now(void)
{
    /* Return the current HAL time in milliseconds. */
    return HAL_GetTick();
}