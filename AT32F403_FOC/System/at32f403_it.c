/**
 ******************************************************************************
 * @file    at32f403_it.c
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   Interrupt handlers implementation
 ******************************************************************************
 */

#include "at32f403_it.h"
#include "at32f403_periph.h"
#include <stdio.h>

/**
 * @brief  This function handles NMI exception.
 * @param  None
 * @retval None
 */
void NMI_Handler(void)
{
}

/**
 * @brief  This function handles Hard Fault exception.
 * @param  None
 * @retval None
 */
void HardFault_Handler(void)
{
    /* Go to infinite loop when Hard Fault exception occurs */
    printf("[HARDFAULT] System halted!\r\n");
    while (1) {
    }
}

/**
 * @brief  This function handles Memory Manage exception.
 * @param  None
 * @retval None
 */
void MemManage_Handler(void)
{
    /* Go to infinite loop when Memory Manage exception occurs */
    while (1) {
    }
}

/**
 * @brief  This function handles Bus Fault exception.
 * @param  None
 * @retval None
 */
void BusFault_Handler(void)
{
    /* Go to infinite loop when Bus Fault exception occurs */
    while (1) {
    }
}

/**
 * @brief  This function handles Usage Fault exception.
 * @param  None
 * @retval None
 */
void UsageFault_Handler(void)
{
    /* Go to infinite loop when Usage Fault exception occurs */
    while (1) {
    }
}

/**
 * @brief  This function handles SVC exception.
 * @param  None
 * @retval None
 */
void SVC_Handler(void)
{
}

/**
 * @brief  This function handles Debug Monitor exception.
 * @param  None
 * @retval None
 */
void DebugMon_Handler(void)
{
}

/**
 * @brief  This function handles PendSVC exception.
 * @param  None
 * @retval None
 */
void PendSV_Handler(void)
{
}

/**
 * @brief  This function handles SysTick Handler.
 * @note   This is overridden by the SysTick_Handler in main.c
 * @param  None
 * @retval None
 */
__attribute__((weak)) void SysTick_Handler(void)
{
    /* This will be overridden by the implementation in main.c or bsp_timer.c */
}

/******************************************************************************/
/*                 AT32F403 Peripherals Interrupt Handlers                   */
/*  Add here the Interrupt Handler for the used peripheral(s) (PPP), for the */
/*  available peripheral interrupt handler's name please refer to the startup*/
/*  file (startup_at32f403arct7.s).                                          */
/******************************************************************************/

/**
 * @brief  This function handles DMA1 Channel1 interrupt request.
 * @note   Used for ADC DMA transfer complete
 * @param  None
 * @retval None
 */
__attribute__((weak)) void DMA1_Channel1_IRQHandler(void)
{
    /* This will be overridden by the implementation in bsp_adc.c */
}

/**
 * @brief  This function handles TMR1 Update and TMR10 interrupts.
 * @param  None
 * @retval None
 */
__attribute__((weak)) void TMR1_OVF_TMR10_IRQHandler(void)
{
    /* TMR1 overflow interrupt (not used) */
}

/**
 * @brief  This function handles TMR2 global interrupt.
 * @note   Used for ADC trigger
 * @param  None
 * @retval None
 */
__attribute__((weak)) void TMR2_GLOBAL_IRQHandler(void)
{
    /* This will be overridden by the implementation in bsp_timer.c */
}

/**
 * @brief  This function handles TMR3 global interrupt.
 * @param  None
 * @retval None
 */
__attribute__((weak)) void TMR3_GLOBAL_IRQHandler(void)
{
    /* This will be overridden by the implementation in bsp_timer.c */
}

/**
 * @brief  This function handles TMR4 global interrupt.
 * @param  None
 * @retval None
 */
__attribute__((weak)) void TMR4_GLOBAL_IRQHandler(void)
{
    /* This will be overridden by the implementation in bsp_timer.c */
}

/**
 * @brief  This function handles TMR5 global interrupt.
 * @param  None
 * @retval None
 */
__attribute__((weak)) void TMR5_GLOBAL_IRQHandler(void)
{
    /* This will be overridden by the implementation in bsp_timer.c */
}

/**
 * @brief  This function handles USART1 global interrupt.
 * @param  None
 * @retval None
 */
__attribute__((weak)) void USART1_IRQHandler(void)
{
    /* USART1 interrupt (not used in polling mode) */
}

/**
 * @brief  This function handles USART2 global interrupt.
 * @param  None
 * @retval None
 */
__attribute__((weak)) void USART2_IRQHandler(void)
{
    /* USART2 interrupt (not used in polling mode) */
}

/**
 * @brief  This function handles CAN1 TX interrupt.
 * @param  None
 * @retval None
 */
__attribute__((weak)) void CAN1_TX_IRQHandler(void)
{
    /* CAN1 TX interrupt */
}

/**
 * @brief  This function handles CAN1 RX0 interrupt.
 * @param  None
 * @retval None
 */
__attribute__((weak)) void CAN1_RX0_IRQHandler(void)
{
    /* CAN1 RX0 interrupt */
}
