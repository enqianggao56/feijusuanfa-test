/*
 * FreeModbus Libary: RT-Thread Port
 * Copyright (C) 2013 Armink <armink.ztl@gmail.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * File: $Id: portserial_m.c,v 1.60 2013/08/13 15:07:05 Armink add Master
 * Functions $
 */

/* ----------------------- Platform includes --------------------------------*/
#include "portdef.h"

/* ----------------------- Modbus includes ----------------------------------*/
#include "mb.h"
#include "mb_m.h"
#include "mbport.h"

#if MB_MASTER_RTU_ENABLED > 0 || MB_MASTER_ASCII_ENABLED > 0

/* ----------------------- Static variables ---------------------------------*/

/* modbus master rs485_serial device */
static UART_HandleTypeDef *rs485_serial;
static uint8_t g_recv_byte;

/* ----------------------- Defines ------------------------------------------*/
/* rs485_serial transmit event */
#define EVENT_SERIAL_TRANS_START (1 << 0)

/* ----------------------- static functions ---------------------------------*/
extern UART_HandleTypeDef huart3;
extern UART_HandleTypeDef huart6;

/* ----------------------- Start implementation -----------------------------*/
void prvvUARTTxReadyISR(void);
void prvvUARTRxISR(void);

/**
 * @brief:  
 * @param:  
 * @retval: 
 * @note:   
**/
BOOL xMBMasterPortSerialInit(UCHAR ucPORT, ULONG ulBaudRate, UCHAR ucDataBits, eMBParity eParity)
{
    /**
     * set 485 mode receive and transmit control IO
     * @note MODBUS_MASTER_RT_CONTROL_PIN_INDEX need be defined by user
     */
    
    /* set rs485_serial name */
    rs485_serial = &huart3;
    
    /* set rs485_serial configure parameter */
    /*
    rs485_serial->Init.BaudRate = ulBaudRate;
    rs485_serial->Init.StopBits = UART_STOPBITS_1;
    
    switch (eParity)
    {
    case MB_PAR_NONE:
    {
        rs485_serial->Init.WordLength = UART_WORDLENGTH_8B;
        rs485_serial->Init.Parity = UART_PARITY_NONE;
        break;
    }
    case MB_PAR_ODD:
    {
        rs485_serial->Init.WordLength = UART_WORDLENGTH_9B;
        rs485_serial->Init.Parity = UART_PARITY_ODD;
        break;
    }
    case MB_PAR_EVEN:
    {
        rs485_serial->Init.WordLength = UART_WORDLENGTH_9B;
        rs485_serial->Init.Parity = UART_PARITY_EVEN;
        break;
    }
    }
    */
    
    /* set rs485_serial configure */
    /*
    if (HAL_UART_Init(rs485_serial) != HAL_OK)
    {
        Error_Handler();
    }
    */
    
    return TRUE;
}

/**
 * @brief:  
 * @param:  
 * @retval: 
 * @note:   
**/
void vMBMasterPortSerialEnable(BOOL xRxEnable, BOOL xTxEnable)
{
    if (xTxEnable == TRUE)
    {
        /* switch 485 to receive mode */
        set_rs485_mode(RS485_TX);
        
        /* enable RX interrupt */
        __HAL_UART_ENABLE_IT(rs485_serial, UART_IT_TC);
    }
    else
    {  
        /* switch 485 to transmit mode */
        set_rs485_mode(RS485_RX);
        
        /* disable RX interrupt */
        __HAL_UART_DISABLE_IT(rs485_serial, UART_IT_TC);
    }
    
    if (xRxEnable == TRUE)
    {
        /* enable TX interrupt */
        __HAL_UART_ENABLE_IT(rs485_serial, UART_IT_RXNE);	
		HAL_UART_Receive_IT(rs485_serial, &g_recv_byte, 1);
    }
    else
    {
        /* disable TX interrupt */
        __HAL_UART_DISABLE_IT(rs485_serial, UART_IT_RXNE);
    }
}
/**
 * @brief:  
 * @param:  
 * @retval: 
 * @note:   
**/
void vMBMasterPortClose(void)
{
    __HAL_UART_DISABLE(rs485_serial);
}

/**
 * @brief:  
 * @param:  
 * @retval: 
 * @note:   
**/
BOOL xMBMasterPortSerialPutByte(CHAR ucByte)
{
	HAL_UART_Transmit_IT(rs485_serial, (uint8_t *)&ucByte, 1);
    return TRUE;
}

/**
 * @brief:  
 * @param:  
 * @retval: 
 * @note:   
**/
BOOL xMBMasterPortSerialGetByte(CHAR *pucByte)
{
    *pucByte = g_recv_byte;
	HAL_UART_Receive_IT(rs485_serial, &g_recv_byte, 1);
    return TRUE;
}

/*
 * Create an interrupt handler for the transmit buffer empty interrupt
 * (or an equivalent) for your target processor. This function should then
 * call pxMBFrameCBTransmitterEmpty( ) which tells the protocol stack that
 * a new character can be sent. The protocol stack will then call
 * xMBPortSerialPutByte( ) to send the character.
 */
void prvvUARTTxReadyISR(void)
{ 
#if MB_MASTER_RTU_ENABLED > 0		
		pxMBMasterFrameCBTransmitterEmpty();
#else		
		pxMBFrameCBTransmitterEmpty();
#endif	
}

/*
 * Create an interrupt handler for the receive interrupt for your target
 * processor. This function should then call pxMBFrameCBByteReceived( ). The
 * protocol stack will then call xMBPortSerialGetByte( ) to retrieve the
 * character.
 */
void prvvUARTRxISR(void) 
{
#if MB_MASTER_RTU_ENABLED > 0
		pxMBMasterFrameCBByteReceived();
#else		
		pxMBFrameCBByteReceived();
#endif
}

#endif
