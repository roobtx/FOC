/**
 ******************************************************************************
 * @file    system_at32f403.h
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   CMSIS Cortex-M4 Device System Source File for AT32F403
 ******************************************************************************
 */

#ifndef __SYSTEM_AT32F403_H
#define __SYSTEM_AT32F403_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/**
 * @brief  System Clock Frequency (Core Clock)
 */
extern uint32_t SystemCoreClock;

/**
 * @brief  Setup the microcontroller system
 *         Initialize the System and update the SystemCoreClock variable.
 * @param  None
 * @retval None
 */
extern void SystemInit(void);

/**
 * @brief  Update SystemCoreClock variable
 * @note   Call this function after changing clock settings
 * @param  None
 * @retval None
 */
extern void SystemCoreClockUpdate(void);

#ifdef __cplusplus
}
#endif

#endif /* __SYSTEM_AT32F403_H */
