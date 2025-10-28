/***********************************************************************************************************************
    @file    canopen_sdo_client.c
    @author  FD Team
    @date    23-August-2024
    @brief   THIS FILE PROVIDES ALL THE SYSTEM FUNCTIONS.
  **********************************************************************************************************************
    @attention

    <h2><center>&copy; Copyright(c) <2024> <MindMotion></center></h2>

      Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
    following conditions are met:
    1. Redistributions of source code must retain the above copyright notice,
       this list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and
       the following disclaimer in the documentation and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or
       promote products derived from this software without specific prior written permission.

      THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
    INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
    DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
    SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
    SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
    WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
    OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
  *********************************************************************************************************************/

/* Define to prevent recursive inclusion */
#define _CANOPEN_PDO_TPDO_C_

/* Files include */
#include <stdio.h>
#include "platform.h"
#include "CANopen.h"

/**
  * @addtogroup MM32F5330_LibSamples
  * @{
  */

/**
  * @addtogroup CANopen
  * @{
  */

/**
  * @addtogroup CANopen_SDO_Client
  * @{
  */

/* Private typedef ****************************************************************************************************/

/* Private define *****************************************************************************************************/

/* Private macro ******************************************************************************************************/

/* Private variables **************************************************************************************************/

/* Private functions **************************************************************************************************/
#define APP_TIM_UPDATE_STEP    1000000
#define APP_TIM_UPDATE_PERIOD  1000

#define TMR_TASK_INTERVAL      (1000)          /* Interval of tmrTask thread in microseconds */
#define INCREMENT_1MS(var)     (var++)         /* Increment 1ms variable in tmrTask */

/**
 * User-defined CAN base structure, passed as argument to CO_init.
 */
struct CANbase {
    uintptr_t baseAddress;  /**< Base address of the CAN module */
};

/* Global variables and objects */
volatile uint32_t   CO_timer1ms = 0U;   /* variable increments each millisecond */
volatile bool app_req_flag = true; /* send SDO req flag. */
volatile bool app_ack_flag = true; /* receive SDO ack flag. */
uint8_t heartbeat[4]= {0xE8u, 0x03u}; /* 0x03E8 = 1000ms. */
uint32_t SDOclient_DataSize;
uint32_t SDOclient_AbortCode;
CO_SDOclient_return_t SDO_ret;

EXTERN flexcan_handle_t FlexCAN_Handle;

void app_tim_init(void);

/***********************************************************************************************************************
  * @brief  This function is CANopen_SDO_Client_Sample entrance
  * @note   main
  * @param  none
  * @retval none
  *********************************************************************************************************************/
int CANopen_SDO_Client_Sample(void){
    CO_NMT_reset_cmd_t reset = CO_RESET_NOT;

    /* Configure microcontroller. */
    /* initialize EEPROM */
    /* Not used. */
    PLATFORM_Init();

    /* increase variable each startup. Variable is stored in EEPROM.
     * TODO: store variables in EEPROM. Now everything is stored in RAM
     */
    OD_powerOnCounter++;

    while(reset != CO_RESET_APP){
/* CANopen communication reset - initialize CANopen objects *******************/
        CO_ReturnError_t err;
        uint16_t timer1msPrevious;

        /* disable CAN and CAN interrupts */
        struct CANbase canBase = {
            .baseAddress = 0u,  /* CAN module address */
        };

        /* initialize CANopen */
        err = CO_init(&canBase, OD_CANNodeID, OD_CANBitRate);
        if(err != CO_ERROR_NO){
            while(1);
            /* CO_errorReport(CO->em, CO_EM_MEMORY_ALLOCATION_ERROR, CO_EMC_SOFTWARE_INTERNAL, err); */
        }

        /* Configure Timer interrupt function for execution every 1 millisecond */
        app_tim_init();

        /* start CAN */
        CO_CANsetNormalMode(CO->CANmodule[0]);

        reset = CO_RESET_NOT;
        timer1msPrevious = CO_timer1ms;

        /* Configure Timer interrupt function for execution every 1 millisecond */
        TIM_Cmd(TIM1, ENABLE);

        while(reset == CO_RESET_NOT){
/* loop for normal program execution ******************************************/
            uint16_t timer1msCopy, timer1msDiff;

            timer1msCopy = CO_timer1ms;
            timer1msDiff = timer1msCopy - timer1msPrevious;
            timer1msPrevious = timer1msCopy;

            /* CANopen process */
            reset = CO_process(CO, timer1msDiff, NULL);

            /* Nonblocking application code may go here. */

            /* Process EEPROM */
        }
    }

/* program exit ***************************************************************/

    /* delete objects from memory */
    CO_delete(CO);

    /* reset */
    return 0;
}

/***********************************************************************************************************************
  * @brief  This function is timer thread executes in constant intervals
  * @note   main
  * @param  none
  * @retval none
  *********************************************************************************************************************/
void tmrTask_thread(void){

    INCREMENT_1MS(CO_timer1ms);

    if (CO->CANmodule[0]->CANnormal) {
        bool_t syncWas;

        /* Process Sync */
        syncWas = CO_process_SYNC(CO, TMR_TASK_INTERVAL);

        /* Read inputs */
        CO_process_RPDO(CO, syncWas);

        /* Further I/O or nonblocking application code may go here. */

        /* Write outputs */
        CO_process_TPDO(CO, syncWas, TMR_TASK_INTERVAL);

        /* Further I/O or nonblocking application code may go here. */
        if (app_req_flag == true && app_ack_flag == true) {
            /* SDO client download init */
            CO_SDOclientDownloadInitiate(CO->SDOclient[0], OD_1017_producerHeartbeatTime, 0u, heartbeat, 2u, false);
            heartbeat[0]++;
            /* clear the req & ack flag. */
            app_req_flag = false;
            app_ack_flag = false;
        }

        if (app_ack_flag == false) {
             /* Process SDO download communication.*/
            SDO_ret = CO_SDOclientDownload(CO->SDOclient[0], 1u, 1000u, &SDOclient_AbortCode);
            if (SDO_ret == CO_SDOcli_ok_communicationEnd) {
                /* The heartbeat time was successfully downloaded. */
                app_ack_flag = true;
            }
            else if (SDO_ret == CO_SDOcli_endedWithTimeout) {
                /* Send the download request again. */
                heartbeat[0]--;
                app_req_flag = true;
                app_ack_flag = true;
            }
        }

        /* Write outputs */
        CO_process_TPDO(CO, syncWas, TMR_TASK_INTERVAL);

        /* verify timer overflow */
        if((TIM_GetITStatus(TIM1, TIM_IT_Update) & TIM_IT_Update) != 0u) {
            CO_errorReport(CO->em, CO_EM_ISR_TIMER_OVERFLOW, CO_EMC_SOFTWARE_INTERNAL, 0u);
            TIM_ClearITPendingBit(TIM1, TIM_IT_Update);
        }
    }
}

/***********************************************************************************************************************
  * @brief  This function is Setup the timer.
  * @note   main
  * @param  none
  * @retval none
  *********************************************************************************************************************/
void app_tim_init(void)
{
    NVIC_InitTypeDef        NVIC_InitStruct;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct;

    RCC_ClocksTypeDef RCC_Clocks;

    RCC_GetClocksFreq(&RCC_Clocks);

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);

    TIM_TimeBaseStructInit(&TIM_TimeBaseInitStruct);
    TIM_TimeBaseInitStruct.TIM_Prescaler         = (RCC_Clocks.PCLK2_Frequency / APP_TIM_UPDATE_STEP - 1);
    TIM_TimeBaseInitStruct.TIM_CounterMode       = TIM_CounterMode_Up;
    TIM_TimeBaseInitStruct.TIM_Period            = (APP_TIM_UPDATE_PERIOD - 1);
    TIM_TimeBaseInitStruct.TIM_ClockDivision     = TIM_CKD_Div1;
    TIM_TimeBaseInitStruct.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM1, &TIM_TimeBaseInitStruct);

    //TIM_ClearFlag(TIM1, TIM_IT_Update);
    TIM1->SR &= ~TIM_IT_Update;
    TIM_ITConfig(TIM1, TIM_IT_Update, ENABLE);

    NVIC_InitStruct.NVIC_IRQChannel = TIM1_UP_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);
}

/***********************************************************************************************************************
  * @brief  This function is CAN interrupt
  * @note   main
  * @param  none
  * @retval none
  *********************************************************************************************************************/
void FlexCAN_IRQHandler(void)
{
    FLEXCAN_TransferHandleIRQ(FLEXCAN, &FlexCAN_Handle);
    CO_CANinterrupt(CO->CANmodule[0]);
    __DSB();
}

/***********************************************************************************************************************
  * @brief  This function is TIM1_UP_IRQHandler
  * @note   main
  * @param  none
  * @retval none
  *********************************************************************************************************************/
void TIM1_UP_IRQHandler(void)
{
    TIM_ClearITPendingBit(TIM1, TIM_IT_Update);
    tmrTask_thread();
}

/**
  * @}
  */

/**
  * @}
  */

/**
  * @}
  */

/********************************************** (C) Copyright MindMotion **********************************************/
