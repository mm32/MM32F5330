/***********************************************************************************************************************
    @file    usart_lincommunication.c
    @author  FAE Team
    @date    08-May-2023
    @brief   THIS FILE PROVIDES ALL THE SYSTEM FUNCTIONS.
  **********************************************************************************************************************
    @attention

    <h2><center>&copy; Copyright(c) <2023> <MindMotion></center></h2>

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
#define _USART_LINCOMMUNICATION_C_

/* Files include */
#include <stdio.h>
#include "platform.h"
#include "usart_lincommunication.h"

/**
  * @addtogroup MM32F5330_LibSamples
  * @{
  */

/**
  * @addtogroup USART
  * @{
  */

/**
  * @addtogroup USART_LinCommunication
  * @{
  */

/* Private typedef ****************************************************************************************************/

/* Private define *****************************************************************************************************/
#define MODE_MASTER_SEND_FRAME  0
#define MODE_MASTER_SEND_HEAD   1
#define MODE_SLAVE              1


/* Private macro ******************************************************************************************************/

/* Private variables **************************************************************************************************/
uint8_t LIN_UART_RxBuffer[99];
uint8_t LIN_UART_RxLength = 0;

uint8_t LIN_MASTER_RxBuffer[20];
uint8_t LIN_MASTER_RxLength = 0;
uint8_t LIN_MASTER_RxFinish = 0;


/* Private functions **************************************************************************************************/

/***********************************************************************************************************************
  * @brief
  * @note   none
  * @param  none
  * @retval none
  *********************************************************************************************************************/
void USART_LIN_Configure(uint32_t Baudrate)
{
	GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;
    NVIC_InitTypeDef  NVIC_InitStruct;
	
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOC, ENABLE);
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOD, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART, ENABLE);
	
    USART_LINCmd(USART1, ENABLE); 
	
	/* PC12 as TX, PD2 as RX, Connect to the lin bus with the phy */
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource12, GPIO_AF_13);
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource2, GPIO_AF_13);
    
	USART_StructInit(&USART_InitStruct);
    USART_InitStruct.USART_BaudRate   = Baudrate;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits   = USART_StopBits_1;
    USART_InitStruct.USART_Parity     = USART_Parity_No;
    USART_InitStruct.USART_Mode       = USART_Mode_Rx | USART_Mode_Tx;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_Init(USART1, &USART_InitStruct);
	  
    GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.GPIO_Pin   = GPIO_Pin_12;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_High;
    GPIO_InitStruct.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOC, &GPIO_InitStruct);

    GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.GPIO_Pin   = GPIO_Pin_2;
    GPIO_InitStruct.GPIO_Mode  = GPIO_Mode_FLOATING;
    GPIO_Init(GPIOD, &GPIO_InitStruct);
	
    USART_Cmd(USART1, ENABLE);
	
    USART_ITConfig(USART1, USART_IT_RXNE , ENABLE);
    USART_ITConfig(USART1, USART_IT_LBDIE, ENABLE);
    USART_ITConfig(USART1, USART_IT_PE, ENABLE);
    USART_ITConfig(USART1, USART_IT_ERR, ENABLE);

    NVIC_InitStruct.NVIC_IRQChannel = USART_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);
}


void LIN_MASTER_SendData(uint8_t data)
{
    
    USART_SendData(USART1, data);
    
    while(USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET)
    {
    }
}

uint8_t LIN_FrameIDToPID(uint8_t frame_id)
{
    uint8_t p0 = 0, p1 = 0, pid = 0xFF;
	uint8_t i = 0;

    uint8_t id_bit[6] = {0, 0, 0, 0, 0, 0};

    if(frame_id < 0x40)
    {
        pid = frame_id;

        for(i = 0; i < 6; i++)
        {
            if(frame_id & (0x01 << i))
            {
                id_bit[i] = 1;
            }
            else
            {
                id_bit[i] = 0;
            }
        }

        p0 =  (id_bit[0] ^ id_bit[1] ^ id_bit[2] ^ id_bit[4]) & 0x01;
        p1 = ~(id_bit[1] ^ id_bit[3] ^ id_bit[4] ^ id_bit[5]) & 0x01;

        if(p0)
        {
            pid |= 0x40;
        }
        
        if(p1)
        {
            pid |= 0x80;
        }

    }

    return pid;
}

uint8_t LIN_PIDToFrameID(uint8_t pid)
{
    uint8_t p0 = 0, p1 = 0, frame_id = 0xFF;
	uint8_t i = 0;

    uint8_t pid_bit[8] = {0, 0, 0, 0, 0, 0, 0, 0};

    for(i = 0; i < 8; i++)
    {
        if(pid & (0x01 << i))
        {
            pid_bit[i] = 1;
        }
        else
        {
            pid_bit[i] = 0;
        }
    }

    p0 =  (pid_bit[0] ^ pid_bit[1] ^ pid_bit[2] ^ pid_bit[4]) & 0x01;
    p1 = ~(pid_bit[1] ^ pid_bit[3] ^ pid_bit[4] ^ pid_bit[5]) & 0x01;

    if((p0 == pid_bit[6]) && (p1 == pid_bit[7]))
    {
        frame_id = pid & 0x3F;
    }

    return frame_id;
}

uint8_t LIN_ClassicChecksum(uint8_t *buff, uint8_t length)
{
    uint16_t check_sum = 0;
    uint8_t i = 0;
    for(i = 0; i < length; i++)
    {
        check_sum += buff[i];

        if(check_sum > 0xFF) check_sum %= 0xFF;
    }

    return ~(uint8_t)(check_sum & 0x00FF);
}

uint8_t LIN_EnhancedChecksum(uint8_t pid, uint8_t *buff, uint8_t length)
{
    uint16_t check_sum = pid;
    uint8_t i = 0;
	
    for(i = 0; i < length; i++)
    {
        check_sum += buff[i];

        if(check_sum > 0xFF)
        {
            check_sum %= 0xFF;
        }
    }

    return ~(uint8_t)(check_sum & 0x00FF);
}

void LIN_MASTER_Break(void)
{
	uint32_t i = 0;

    USART_SendBreak(USART1);

	for(i=0;i<10000;i++)
    {
	
	}	

    while(USART1->CR1 & (1<0))
    {

    }
}

void LIN_MASTER_SyncByte(void)
{
    LIN_MASTER_SendData(0x55);
}

void LIN_MASTER_SendHeader(uint8_t pid)
{
    LIN_MASTER_Break();

    LIN_MASTER_SyncByte();

    LIN_MASTER_SendData(pid);
}

void LIN_Master_SendFrame(uint8_t frame_id, uint8_t *buff, uint8_t length)
{
    uint8_t pid         = LIN_FrameIDToPID(frame_id);
    uint8_t check_sum   = 0;
	uint8_t i = 0;

    if((frame_id == 0x3C) || (frame_id == 0x3D))
    {
        check_sum = LIN_ClassicChecksum(buff, length);
    }
    else
    {
        check_sum = LIN_EnhancedChecksum(pid, buff, length);
    }

    LIN_MASTER_SendHeader(pid);

    for(i = 0; i < length; i++)
    {
        LIN_MASTER_SendData(buff[i]);
    }

    LIN_MASTER_SendData(check_sum);
}

void LIN_slave_SendFrame(uint8_t frame_id, uint8_t length)
{
	uint8_t Buffer[3] = {0x56, 0x78, 0x90};
	uint8_t i = 0;
	
    uint8_t pid         = LIN_FrameIDToPID(frame_id);
    uint8_t check_sum   = 0;

    if((frame_id == 0x3C) || (frame_id == 0x3D))
    {
        check_sum = LIN_ClassicChecksum(Buffer, length);
    }
    else
    {
        check_sum = LIN_EnhancedChecksum(pid, Buffer, length);
    }


    for(i = 0; i < length; i++)
    {
        LIN_MASTER_SendData(Buffer[i]);
    }

    LIN_MASTER_SendData(check_sum);
}

bool LIN_MASTER_Test(uint8_t frame_id, uint8_t mode)
{
    uint8_t Buffer[2] = {0x0F, 0x55};

    if(frame_id < 0x40)
    {
        if(mode == MODE_MASTER_SEND_FRAME)
        {
            LIN_Master_SendFrame(frame_id, Buffer, sizeof(Buffer));
        }
        else if (mode == MODE_MASTER_SEND_HEAD)
        {
            LIN_MASTER_SendHeader(LIN_FrameIDToPID(frame_id));
        }	
    }
    else
    {
        return 0;
    }
    
    return 1;
}

void USART_IRQHandler(void)
{
	if ((RESET != USART_GetITStatus(USART1, USART_IT_PE)) ||
        (RESET != USART_GetITStatus(USART1, USART_IT_ERR)))
    {
        USART_ReceiveData(USART1);
    }

    if(USART_GetFlagStatus(USART1, USART_FLAG_RXNE))
    {
        LIN_UART_RxBuffer[LIN_UART_RxLength++] = USART1->DR & 0x00FF;

        if(LIN_UART_RxLength == 100)
        {
            LIN_UART_RxLength = 0;
        }

		if((LIN_UART_RxBuffer[1] == 0x7d) && (MODE_SLAVE == 1))
		{
			LIN_UART_RxBuffer[1] = 0;
			LIN_slave_SendFrame(0x3d,3);
    	}

        USART_ClearFlag(USART1, USART_FLAG_RXNE);
    }

    if(USART_GetFlagStatus(USART1, USART_FLAG_LBD))
    {
        LIN_UART_RxLength = 0;
        USART_ClearFlag(USART1, USART_FLAG_LBD);
    }
}

/***********************************************************************************************************************
  * @brief
  * @note   none
  * @param  none
  * @retval none
  *********************************************************************************************************************/
void USART_LinCommunication_Sample(void)
{

    printf("\r\nTest %s", __FUNCTION__);

    USART_LIN_Configure(20000);

    while (1)  
    {	
        if(MODE_SLAVE == 0) 
        {
            LIN_MASTER_Test(0x3D, MODE_MASTER_SEND_FRAME);
            PLATFORM_DelayMS(500);
        }
    }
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

