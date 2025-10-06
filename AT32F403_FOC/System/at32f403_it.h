/**
 ******************************************************************************
 * @file    at32f403_it.h
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   Interrupt handlers header file
 ******************************************************************************
 */

#ifndef __AT32F403_IT_H
#define __AT32F403_IT_H

#ifdef __cplusplus
extern "C" {
#endif

/* Cortex-M4 Processor Exceptions Handlers */
void NMI_Handler(void);
void HardFault_Handler(void);
void MemManage_Handler(void);
void BusFault_Handler(void);
void UsageFault_Handler(void);
void SVC_Handler(void);
void DebugMon_Handler(void);
void PendSV_Handler(void);
void SysTick_Handler(void);

/* AT32F403 Peripheral Interrupt Handlers */
void DMA1_Channel1_IRQHandler(void);
void TMR1_OVF_TMR10_IRQHandler(void);
void TMR2_GLOBAL_IRQHandler(void);
void TMR3_GLOBAL_IRQHandler(void);
void TMR4_GLOBAL_IRQHandler(void);
void TMR5_GLOBAL_IRQHandler(void);
void USART1_IRQHandler(void);
void USART2_IRQHandler(void);
void CAN1_TX_IRQHandler(void);
void CAN1_RX0_IRQHandler(void);

#ifdef __cplusplus
}
#endif

#endif /* __AT32F403_IT_H */
