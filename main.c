/*******************************************************************************
* File Name:   main.c
*
* Description: This is the source code for Hello World Example using PDL APIs
*              for ModusToolbox.
*
* Related Document: See README.md
*
*
*******************************************************************************
* (c) 2024-2026, Infineon Technologies AG, or an affiliate of Infineon
* Technologies AG. All rights reserved.
* This software, associated documentation and materials ("Software") is
* owned by Infineon Technologies AG or one of its affiliates ("Infineon")
* and is protected by and subject to worldwide patent protection, worldwide
* copyright laws, and international treaty provisions. Therefore, you may use
* this Software only as provided in the license agreement accompanying the
* software package from which you obtained this Software. If no license
* agreement applies, then any use, reproduction, modification, translation, or
* compilation of this Software is prohibited without the express written
* permission of Infineon.
*
* Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
* IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
* INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
* THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
* SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
* Infineon reserves the right to make changes to the Software without notice.
* You are responsible for properly designing, programming, and testing the
* functionality and safety of your intended application of the Software, as
* well as complying with any legal requirements related to its use. Infineon
* does not guarantee that the Software will be free from intrusion, data theft
* or loss, or other breaches ("Security Breaches"), and Infineon shall have
* no liability arising out of any Security Breaches. Unless otherwise
* explicitly approved by Infineon, the Software may not be used in any
* application where a failure of the Product or any consequences of the use
* thereof can reasonably be expected to result in personal injury.
*******************************************************************************/


/*******************************************************************************
* Header Files
*******************************************************************************/
#include "cy_pdl.h"
#include "cybsp.h"
#include "cy_retarget_io.h"
#include "mtb_hal.h"

/*******************************************************************************
* Macros
*******************************************************************************/
/* Interrupt priority for TXDMA */
#define TXDMA_INTERRUPT_PRIORITY (7u)
/*******************************************************************************
* Global Variables
*******************************************************************************/
/* For the Retarget -IO (Debug UART) usage */
static cy_stc_scb_uart_context_t    DEBUG_UART_context;           /** UART context */
static mtb_hal_uart_t               DEBUG_UART_hal_obj;           /** Debug UART HAL object  */

/*******************************************************************************
* Function Prototypes
*******************************************************************************/
void rx_dma_complete(void);
void configure_rx_dma(uint32_t *rx_data);
/*******************************************************************************
* Function Definitions
*******************************************************************************/

/*******************************************************************************
* Function Name: main
********************************************************************************
* Summary:
* This is the main function. It sets up a timer to trigger a periodic interrupt.
* The main while loop checks for the status of a flag set by the interrupt and
* toggles an LED at 1Hz to create an LED blinky. Will be achieving the 1Hz Blink
* rate. The while loop also checks whether the 'Enter' key was pressed and
* stops/restarts LED blinking.
*
* Parameters:
*  void
*
* Return:
*  int
*
*******************************************************************************/
int main(void)
{
    cy_rslt_t result;
    uint32_t  rx_data = 0;

    /* Initialize the device and board peripherals */
    result = cybsp_init();

    /* Board init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Enable global interrupts */
    __enable_irq();

    /* Debug UART init */
    result = (cy_rslt_t)Cy_SCB_UART_Init(DEBUG_UART_HW, &DEBUG_UART_config, &DEBUG_UART_context);

    /* UART init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    Cy_SCB_UART_Enable(DEBUG_UART_HW);

    /* Setup the HAL UART */
    result = mtb_hal_uart_setup(&DEBUG_UART_hal_obj, &DEBUG_UART_hal_config, &DEBUG_UART_context, NULL);

    /* HAL UART init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    result = cy_retarget_io_init(&DEBUG_UART_hal_obj);

    /* HAL retarget_io init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /*start HPPASS*/
    HPPASS_start();

    /*Sine wave PWM init*/
    Cy_TCPWM_PWM_Init(ADC_TRIG_PWM_HW, ADC_TRIG_PWM_NUM, &ADC_TRIG_PWM_config);
    Cy_TCPWM_PWM_Enable(ADC_TRIG_PWM_HW, ADC_TRIG_PWM_NUM);
    Cy_TCPWM_TriggerStart_Single(ADC_TRIG_PWM_HW, ADC_TRIG_PWM_NUM);

    configure_rx_dma(&rx_data);    

    /* \x1b[2J\x1b[;H - ANSI ESC sequence for clear screen */
    printf("\x1b[2J\x1b[;H");
    printf("************************************************************\r\n");
    printf("PSOC Control C3: ADC trigger DMA\r\n");
    printf("************************************************************\r\n\n");
    printf("Rotate the potentiometer to change the ADC input.\r\n\n");

    for (;;)
    {
        printf("ADC Data received through DMA %4d\r", (int)rx_data);
    }
}

/******************************************************************************
* Function Name: configure_rx_dma
*******************************************************************************
*
* Summary:      This function configure the receive DMA block 
*
* Parameters:   rx_data
*
* Return:       (uint32_t) INIT_SUCCESS or INIT_FAILURE
*
******************************************************************************/
void configure_rx_dma(uint32_t *rx_data)
{
     cy_en_dma_status_t dma_init_status;
     const cy_stc_sysint_t intTxDma_cfg =
     {
         .intrSrc      = ADC_DATA_DMA_IRQ,
         .intrPriority = TXDMA_INTERRUPT_PRIORITY
     };
     /* Initialize descriptor */
     dma_init_status = Cy_DMA_Descriptor_Init(&ADC_DATA_DMA_Descriptor_0, &ADC_DATA_DMA_Descriptor_0_config);
     if (dma_init_status!=CY_DMA_SUCCESS)
     {
         CY_ASSERT(0);
     }

     dma_init_status = Cy_DMA_Channel_Init(ADC_DATA_DMA_HW, ADC_DATA_DMA_CHANNEL, &ADC_DATA_DMA_channelConfig);
     if (dma_init_status!=CY_DMA_SUCCESS)
     {
         CY_ASSERT(0);
     }

     /* Set source and destination for descriptor 1 */
     Cy_DMA_Descriptor_SetSrcAddress(&ADC_DATA_DMA_Descriptor_0, (void*)&HPPASS_SAR_CHAN_RESULT(HPPASS_BASE, CYBSP_POT_CHAN_IDX));
     Cy_DMA_Descriptor_SetDstAddress(&ADC_DATA_DMA_Descriptor_0, (void*)rx_data);

     /* Initialize and enable the interrupt from TxDma */
     Cy_SysInt_Init(&intTxDma_cfg,&rx_dma_complete);
     NVIC_EnableIRQ((IRQn_Type)intTxDma_cfg.intrSrc);

      /* Enable DMA interrupt source. */
     Cy_DMA_Channel_SetInterruptMask(ADC_DATA_DMA_HW, ADC_DATA_DMA_CHANNEL, CY_DMA_INTR_MASK);
     /* Enable DMA block to start descriptor execution process */

     Cy_DMA_Enable(ADC_DATA_DMA_HW);
     Cy_DMA_Channel_Enable(ADC_DATA_DMA_HW, ADC_DATA_DMA_CHANNEL);
}

/******************************************************************************
* Function Name: rx_dma_complete
*******************************************************************************
*
* Summary:      This function check the rx DMA status
*
* Parameters:   None
*
* Return:       None
*
******************************************************************************/
void rx_dma_complete(void)
{
     /* Check tx DMA status */
     if ((CY_DMA_INTR_CAUSE_COMPLETION    != Cy_DMA_Channel_GetStatus(ADC_DATA_DMA_HW, ADC_DATA_DMA_CHANNEL)) &&
         (CY_DMA_INTR_CAUSE_CURR_PTR_NULL != Cy_DMA_Channel_GetStatus(ADC_DATA_DMA_HW, ADC_DATA_DMA_CHANNEL)))
     {
         /* DMA error occurred while RX operations */
         CY_ASSERT(0);
     }

     /* Clear rx DMA interrupt */
     Cy_DMA_Channel_ClearInterrupt(ADC_DATA_DMA_HW, ADC_DATA_DMA_CHANNEL);
}

/* [] END OF FILE */
