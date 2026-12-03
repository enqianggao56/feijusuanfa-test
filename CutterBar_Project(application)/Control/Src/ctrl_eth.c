
/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          :  
  * Description        :  
  *                      
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ctrl_eth.h"
#include "eth.h"

#include "FreeRTOS.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN Define */
 
/* USER CODE END Define */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN Macro */

/* USER CODE END Macro */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */
int32_t ETH_PHY_IO_Init(void);
int32_t ETH_PHY_IO_DeInit (void);
int32_t ETH_PHY_IO_ReadReg(uint32_t DevAddr, uint32_t RegAddr, uint32_t *pRegVal);
int32_t ETH_PHY_IO_WriteReg(uint32_t DevAddr, uint32_t RegAddr, uint32_t RegVal);
int32_t ETH_PHY_IO_GetTick(void);

    
/* USER CODE END PFP */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
dp83848_Object_t DP83848;

DP83848_IOCtx_t  DP83848_IOCtx = {
    ETH_PHY_IO_Init,
    ETH_PHY_IO_DeInit,
    ETH_PHY_IO_WriteReg,
    ETH_PHY_IO_ReadReg,
    ETH_PHY_IO_GetTick
};

RxBuffer_t RxBuff[12];
static uint8_t RxBuffPos = 0;

/* USER CODE END PV */

/* External functions --------------------------------------------------------*/
/* USER CODE BEGIN ExternalFunctions */

    
/* USER CODE END ExternalFunctions */

/* USER CODE BEGIN 0 */
/**
  * @brief  Initializes the MDIO interface GPIO and clocks.
  * @param  None
  * @retval 0 if OK, -1 if ERROR
  */
int32_t ETH_PHY_IO_Init(void)
{
  /* We assume that MDIO GPIO configuration is already done
     in the ETH_MspInit() else it should be done here
  */

  /* Configure the MDIO Clock */
  HAL_ETH_SetMDIOClockRange(&heth);

  return 0;
}

/**
  * @brief  De-Initializes the MDIO interface .
  * @param  None
  * @retval 0 if OK, -1 if ERROR
  */
int32_t ETH_PHY_IO_DeInit (void)
{
  return 0;
}

/**
  * @brief  Read a PHY register through the MDIO interface.
  * @param  DevAddr: PHY port address
  * @param  RegAddr: PHY register address
  * @param  pRegVal: pointer to hold the register value
  * @retval 0 if OK -1 if Error
  */
int32_t ETH_PHY_IO_ReadReg(uint32_t DevAddr, uint32_t RegAddr, uint32_t *pRegVal)
{
  if(HAL_ETH_ReadPHYRegister(&heth, DevAddr, RegAddr, pRegVal) != HAL_OK)
  {
    return -1;
  }

  return 0;
}

/**
  * @brief  Write a value to a PHY register through the MDIO interface.
  * @param  DevAddr: PHY port address
  * @param  RegAddr: PHY register address
  * @param  RegVal: Value to be written
  * @retval 0 if OK -1 if Error
  */
int32_t ETH_PHY_IO_WriteReg(uint32_t DevAddr, uint32_t RegAddr, uint32_t RegVal)
{
  if(HAL_ETH_WritePHYRegister(&heth, DevAddr, RegAddr, RegVal) != HAL_OK)
  {
    return -1;
  }

  return 0;
}

/**
  * @brief  Get the time in millisecons used for internal PHY driver process.
  * @retval Time value
  */
int32_t ETH_PHY_IO_GetTick(void)
{
  return HAL_GetTick();
}

/* USER CODE END 0 */

/* USER CODE BEGIN 1 */
/**
 * @brief:  
 * @param:  
 * @retval: 
 * @note:   
**/
void HAL_ETH_RxAllocateCallback(uint8_t **buff)
{
    uint32_t offset = 0;
    
    /* USER CODE BEGIN HAL ETH RxAllocateCallback */
    struct pbuffer *p = &RxBuff[RxBuffPos++].pbuffer;
    if (p)
    {
        offset =  offsetof(RxBuffer_t, buff);
        /* Get the buff from the struct pbuf address. */
        *buff = (uint8_t *)p + offset;
        memset(*buff,0,1536);
        RxBuffPos = RxBuffPos%12;
    }
    else
    {
        *buff = NULL;
    }
    /* USER CODE END HAL ETH RxAllocateCallback */
}

void HAL_ETH_RxLinkCallback(void **pStart, void **pEnd, uint8_t *buff, uint16_t Length)
{
    uint32_t offset = 0;
    
    /* USER CODE BEGIN HAL ETH RxLinkCallback */

    struct pbuffer **ppStart = (struct pbuffer **)pStart;
    struct pbuffer **ppEnd = (struct pbuffer **)pEnd;
    struct pbuffer *p = NULL;

    /* Get the struct pbuf from the buff address. */
    offset = offsetof(RxBuffer_t, buff);
    p = (struct pbuffer *)(buff - offset);
    p->next = NULL;
    p->total_len = 0;
    p->len = Length;

    /* Chain the buffer. */
    if (!*ppStart)
    {
        /* The first buffer of the packet. */
        *ppStart = p;
    }
    else
    {
        /* Chain the buffer to the end of the packet. */
        (*ppEnd)->next = p;
    }
    *ppEnd  = p;

    /* Update the total length of all the buffers of the chain. Each pbuf in the chain should have its tot_len
    * set to its own length, plus the length of all the following pbufs in the chain. */
    for (p = *ppStart; p != NULL; p = p->next)
    {
        p->total_len += Length;
    }

    /* Invalidate data cache because Rx DMA's writing to physical memory makes it stale. */
    SCB_InvalidateDCache_by_Addr((uint32_t *)buff, Length);

    /* USER CODE END HAL ETH RxLinkCallback */
}

/* USER CODE END 1 */

/* USER CODE BEGIN 2 */
/**
  * @brief In this function, the hardware should be initialized.
  * Called from ethernetif_init().
  *
  * @param netif the already initialized lwip network interface structure
  *        for this ethernetif
  */
void BSP_ETH_Init(void)
{
    uint32_t duplex, speed = 0;
    int32_t PHYLinkState = 0;
    ETH_MACConfigTypeDef MACConf = {0};
      
    MX_ETH_Init();
    
    HAL_GPIO_WritePin(ETH_NRST_GPIO_Port,ETH_NRST_Pin,GPIO_PIN_RESET);
    HAL_Delay(50);
    HAL_GPIO_WritePin(ETH_NRST_GPIO_Port,ETH_NRST_Pin,GPIO_PIN_SET);
    HAL_Delay(50);

    /* Initialize the RX POOL */

    /* Set PHY IO functions */
    DP83848_RegisterBusIO(&DP83848, &DP83848_IOCtx);

    /* Initialize the DP83848 ETH PHY */
    DP83848_Init(&DP83848);
//    HAL_Delay(5000);
    
    PHYLinkState = DP83848_GetLinkState(&DP83848);

    switch (PHYLinkState)
    {
        case DP83848_STATUS_100MBITS_FULLDUPLEX:
            duplex = ETH_FULLDUPLEX_MODE;
            speed = ETH_SPEED_100M;
        break;
        case DP83848_STATUS_100MBITS_HALFDUPLEX:
            duplex = ETH_HALFDUPLEX_MODE;
            speed = ETH_SPEED_100M;
        break;
        case DP83848_STATUS_10MBITS_FULLDUPLEX:
            duplex = ETH_FULLDUPLEX_MODE;
            speed = ETH_SPEED_10M;
        break;
        case DP83848_STATUS_10MBITS_HALFDUPLEX:
            duplex = ETH_HALFDUPLEX_MODE;
            speed = ETH_SPEED_10M;
        break;
        default:
            duplex = ETH_FULLDUPLEX_MODE;
            speed = ETH_SPEED_100M;
        break;
    }

    /* Get MAC Config MAC */
    HAL_ETH_GetMACConfig(&heth, &MACConf);
    MACConf.DuplexMode = duplex;
    MACConf.Speed = speed;
    HAL_ETH_SetMACConfig(&heth, &MACConf);

    HAL_ETH_Start(&heth);
}

/* USER CODE END 2 */

/* USER CODE BEGIN 3 */

/**
 * @brief:  
 * @param:  
 * @retval: 
 * @note:   
**/
void EtherCat_Initial(void)
{
    BSP_ETH_Init();
}


/* USER CODE END 0 */

/* USER CODE BEGIN 1 */
/**
 * @brief:  
 * @param:  
 * @retval: 
 * @note:   
**/
int EthWrPacket(void* pBuff, int Len)
{
    HAL_StatusTypeDef HalStatus;    
    ETH_BufferTypeDef Txbuffer;
    ETH_TxPacketConfig TxConfig;

    memset(&Txbuffer, 0 , sizeof(ETH_BufferTypeDef));
    memset(&TxConfig, 0 , sizeof(ETH_TxPacketConfig));  
    
    Txbuffer.buffer = pvPortMalloc(1536);
    Txbuffer.len = Len;
    memcpy(Txbuffer.buffer,pBuff,Txbuffer.len);
    Txbuffer.next = NULL;
    
    /* Clean and Invalidate data cache */
    SCB_CleanInvalidateDCache();  
    
    TxConfig.Attributes = ETH_TX_PACKETS_FEATURES_CSUM | ETH_TX_PACKETS_FEATURES_CRCPAD;
    TxConfig.ChecksumCtrl = ETH_CHECKSUM_IPHDR_PAYLOAD_INSERT_PHDR_CALC;
    TxConfig.CRCPadCtrl = ETH_CRC_PAD_INSERT;

    TxConfig.Length = Len;
    TxConfig.TxBuffer = &Txbuffer;

    HalStatus = HAL_ETH_Transmit(&heth, &TxConfig, 10000);
    if (HalStatus == HAL_OK) 
    {
        HAL_ETH_ReleaseTxPacket(&heth);
    } 
    vPortFree(Txbuffer.buffer);
    
    return Len;
    
} 
/**
 * @brief:  
 * @param:  
 * @retval: 
 * @note:   
**/
int EthRdPacket(void* pBuff)
{
    HAL_StatusTypeDef HalStatus;   
    struct pbuffer *p = NULL;
    void *buffer = NULL;
    
    HalStatus = HAL_ETH_ReadData(&heth, (void**)&p);
    if (HalStatus == HAL_OK) 
    {
        if (p != NULL)
        {
            buffer = (uint8_t *)p + offsetof(RxBuffer_t, buff);
            memcpy(pBuff,buffer,p->len);
            
            return p->len;
        }
    }
    return 0; 
}  

/* USER CODE END 3 */

/************************ (C) COPYRIGHT  *****END OF FILE****/
