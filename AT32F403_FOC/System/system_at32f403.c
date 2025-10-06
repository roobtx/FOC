/**
 ******************************************************************************
 * @file    system_at32f403.c
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   CMSIS Cortex-M4 Device Peripheral Access Layer System Source File
 ******************************************************************************
 * @note    This file configures the system clock to 240MHz using:
 *          - External crystal: 8MHz
 *          - PLL multiplier: 30x
 *          - AHB divider: 1 (240MHz)
 *          - APB1 divider: 2 (120MHz)
 *          - APB2 divider: 2 (120MHz)
 ******************************************************************************
 */

#include "system_at32f403.h"
#include "at32f403_periph.h"

/**
 * @brief  System Clock Frequency (Core Clock)
 */
uint32_t SystemCoreClock = 240000000;

/**
 * @brief  Configure the System clock frequency, AHB/APBx prescalers
 * @param  None
 * @retval None
 */
static void SetSysClock(void)
{
    __IO uint32_t StartUpCounter = 0, HSEStatus = 0;

    /* Enable HSE */
    CRM->ctrl_bit.hexten = TRUE;

    /* Wait till HSE is ready and if timeout is reached exit */
    do {
        HSEStatus = CRM->ctrl_bit.hextbl;
        StartUpCounter++;
    } while ((HSEStatus == 0) && (StartUpCounter != 0x5000));

    if (CRM->ctrl_bit.hextbl != RESET) {
        /* Flash wait state configuration */
        /* 7 wait states for 240MHz @ 3.3V */
        FLASH->wscr = 0x07;

        /* Enable Prefetch Buffer */
        FLASH->wscr_bit.prftben = TRUE;

        /* HCLK = SYSCLK */
        CRM->cfg_bit.ahbdiv = CRM_AHB_DIV_1;

        /* PCLK2 = HCLK/2 = 120MHz */
        CRM->cfg_bit.apb2div = CRM_APB2_DIV_2;

        /* PCLK1 = HCLK/2 = 120MHz */
        CRM->cfg_bit.apb1div = CRM_APB1_DIV_2;

        /* PLL configuration: PLLCLK = HSE * 30 = 8MHz * 30 = 240MHz */
        CRM->cfg_bit.pllhextdiv = FALSE;      /* HSE not divided */
        CRM->cfg_bit.pllmult = CRM_PLL_MULT_30;  /* PLL multiplier = 30 */
        CRM->cfg_bit.pllrcs = CRM_PLL_SOURCE_HEXT;  /* PLL source = HSE */

        /* Enable PLL */
        CRM->ctrl_bit.pllen = TRUE;

        /* Wait till PLL is ready */
        while (CRM->ctrl_bit.pllstbl == RESET) {
        }

        /* Select PLL as system clock source */
        CRM->cfg_bit.sclksel = CRM_SCLK_PLL;

        /* Wait till PLL is used as system clock source */
        while (CRM->cfg_bit.sclksts != CRM_SCLK_PLL) {
        }
    } else {
        /* If HSE fails to start-up, the application will have wrong clock configuration. */
        /* User can add here some code to deal with this error */
        while (1) {
        }
    }
}

/**
 * @brief  Setup the microcontroller system
 *         Initialize the System and update the SystemCoreClock variable.
 * @param  None
 * @retval None
 */
void SystemInit(void)
{
    /* FPU settings (Cortex-M4F) */
#if (__FPU_PRESENT == 1) && (__FPU_USED == 1)
    /* Set CP10 and CP11 Full Access */
    SCB->CPACR |= ((3UL << 10*2) | (3UL << 11*2));
#endif

    /* Reset the CRM clock configuration to the default reset state */
    /* Set HICKEN bit */
    CRM->ctrl_bit.hicken = TRUE;

    /* Reset all other bits */
    CRM->cfg = 0x00000000;

    /* Reset HEXTEN, PLLEN bits */
    CRM->ctrl &= 0xFEF6FFFF;

    /* Reset HEXTBYPS bit */
    CRM->ctrl_bit.hextbyps = FALSE;

    /* Disable all interrupts and clear pending bits */
    CRM->clkint = 0x009F0000;

    /* Configure the System clock frequency */
    SetSysClock();

    /* Update SystemCoreClock global variable */
    SystemCoreClockUpdate();
}

/**
 * @brief  Update SystemCoreClock variable according to Clock Register Values.
 * @note   This function should be called after clock configuration change.
 * @param  None
 * @retval None
 */
void SystemCoreClockUpdate(void)
{
    uint32_t tmp = 0, pllmult = 0, pllsource = 0, pllhextdiv = 0;

    /* Get SYSCLK source */
    tmp = CRM->cfg_bit.sclksts;

    switch (tmp) {
        case CRM_SCLK_HICK:  /* HICK used as system clock */
            SystemCoreClock = 8000000;
            break;

        case CRM_SCLK_HEXT:  /* HEXT used as system clock */
            SystemCoreClock = 8000000;
            break;

        case CRM_SCLK_PLL:  /* PLL used as system clock */
            /* Get PLL clock source and multiplication factor */
            pllmult = CRM->cfg_bit.pllmult;
            pllsource = CRM->cfg_bit.pllrcs;
            pllhextdiv = CRM->cfg_bit.pllhextdiv;

            /* Calculate PLL multiplier */
            pllmult = (pllmult + 2);

            if (pllsource == CRM_PLL_SOURCE_HEXT) {
                /* HSE used as PLL clock source */
                if (pllhextdiv == 0) {
                    /* HSE not divided */
                    SystemCoreClock = (8000000 * pllmult);
                } else {
                    /* HSE divided by 2 */
                    SystemCoreClock = ((8000000 / 2) * pllmult);
                }
            } else {
                /* HICK used as PLL clock source */
                SystemCoreClock = (8000000 / 2 * pllmult);
            }
            break;

        default:
            SystemCoreClock = 8000000;
            break;
    }

    /* Compute HCLK clock frequency */
    /* Get HCLK prescaler */
    tmp = (CRM->cfg & 0xF0) >> 4;

    /* HCLK divider table */
    const uint8_t AHBPrescTable[16] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 6, 7, 8, 9};

    if (tmp < 8) {
        SystemCoreClock = SystemCoreClock;
    } else {
        SystemCoreClock = SystemCoreClock >> AHBPrescTable[tmp];
    }
}
