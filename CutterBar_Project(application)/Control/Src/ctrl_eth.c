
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
#include "task.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN Define */
#define ETH_RX_BUFFER_COUNT     12U
#define ETH_RX_FRAME_MAX_BYTES  1518U
#define ETH_TX_TIMEOUT_MS       5U
#define ETH_PHY_RESET_DELAY_MS  50U
#define ETH_PHY_LINK_POLL_MS    50U
#define ETH_PHY_LINK_TIMEOUT_MS 4000U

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

__ALIGNED(32) RxBuffer_t RxBuff[ETH_RX_BUFFER_COUNT] __attribute__((section(".ETH_DMA_BUF")));
static uint8_t RxBuffPos = 0;
__ALIGNED(32) static uint8_t tx_buf[1536] __attribute__((section(".ETH_DMA_BUF")));
static struct
{
    // 发送任务在短临界区内独占缓冲；网口重新初始化时复位。
    uint8_t busy;
} sEthTx;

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
    /* USER CODE BEGIN HAL ETH RxAllocateCallback */
    *buff = RxBuff[RxBuffPos].buff;
    RxBuffPos = (uint8_t)((RxBuffPos + 1U) % ETH_RX_BUFFER_COUNT);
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

    // DMA 已交还非缓存缓冲，完成帧链更新后再由收包方读取。
    __DMB();

    /* USER CODE END HAL ETH RxLinkCallback */
}

/* USER CODE END 1 */

/* USER CODE BEGIN 2 */
/*********************************************************
Name:    eth_delay_ms
Funtion: 非实时网口初始化延时
Input:   ms 延时毫秒数
Output:  无
Date:    2026-12-06
Author:  Codex
Other:   调度器运行时让出 CPU
*********************************************************/
static void eth_delay_ms(uint32_t ms)
{
    if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
    {
        vTaskDelay(pdMS_TO_TICKS(ms));
    }
    else
    {
        HAL_Delay(ms);
    }
}

/**
  * @brief In this function, the hardware should be initialized.
  * Called from ethernetif_init().
  *
  * @param netif the already initialized lwip network interface structure
  *        for this ethernetif
  */
void BSP_ETH_Init(void)
{
    uint32_t duplex, speed, wait_ms;
    int32_t PHYLinkState = DP83848_STATUS_LINK_DOWN;
    ETH_MACConfigTypeDef MACConf = {0};

    // 仅建链或恢复任务独占网口时复位；丢弃上一轮未收完的帧链。
    (void)HAL_ETH_Stop(&heth);
    (void)HAL_ETH_DeInit(&heth);
    (void)DP83848_DeInit(&DP83848);
    memset(&heth.RxDescList, 0, sizeof(heth.RxDescList));
    memset(&heth.TxDescList, 0, sizeof(heth.TxDescList));
    RxBuffPos = 0U;
    MX_ETH_Init();
    sEthTx.busy = 0U;

    HAL_GPIO_WritePin(ETH_NRST_GPIO_Port, ETH_NRST_Pin, GPIO_PIN_RESET);
    eth_delay_ms(ETH_PHY_RESET_DELAY_MS);
    HAL_GPIO_WritePin(ETH_NRST_GPIO_Port, ETH_NRST_Pin, GPIO_PIN_SET);
    eth_delay_ms(ETH_PHY_RESET_DELAY_MS);

    DP83848_RegisterBusIO(&DP83848, &DP83848_IOCtx);
    if (DP83848_Init(&DP83848) != DP83848_STATUS_OK)
    {
        return;
    }
    for (wait_ms = 0U; wait_ms < ETH_PHY_LINK_TIMEOUT_MS; wait_ms += ETH_PHY_LINK_POLL_MS)
    {
        PHYLinkState = DP83848_GetLinkState(&DP83848);
        if ((PHYLinkState == DP83848_STATUS_100MBITS_FULLDUPLEX) ||
            (PHYLinkState == DP83848_STATUS_100MBITS_HALFDUPLEX) ||
            (PHYLinkState == DP83848_STATUS_10MBITS_FULLDUPLEX) ||
            (PHYLinkState == DP83848_STATUS_10MBITS_HALFDUPLEX))
        {
            break;
        }
        eth_delay_ms(ETH_PHY_LINK_POLL_MS);
    }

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

    if (HAL_ETH_Start(&heth) == HAL_OK)
    {
        sEthTx.busy = 0U;
    }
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
/*********************************************************
Name:    EthWrPacket
Funtion: 提交 EtherCAT 帧并保留缓冲至 DMA 完成
Input:   pBuff 帧数据，Len 帧长度
Output:  发送字节数或 -1
Date:    2026-12-05
Author:  Codex
Other:   无
*********************************************************/
int EthWrPacket(void *pBuff, int Len)
{
    ETH_BufferTypeDef buffer = {0};
    ETH_TxPacketConfig config = {0};
    ETH_DMADescTypeDef *desc;
    uint32_t index;
    HAL_StatusTypeDef status;

    if ((pBuff == NULL) || (Len <= 0) || ((uint32_t)Len > sizeof(tx_buf)))
    {
        return -1;
    }

    taskENTER_CRITICAL();
    if (sEthTx.busy != 0U)
    {
        taskEXIT_CRITICAL();
        return -1;
    }
    sEthTx.busy = 1U;
    taskEXIT_CRITICAL();

    memcpy(tx_buf, pBuff, (size_t)Len);
    // 非缓存 SRAM3：交给 DMA 前完成本帧的全部写入。
    __DSB();
    buffer.buffer = tx_buf;
    buffer.len = (uint32_t)Len;
    config.Attributes = ETH_TX_PACKETS_FEATURES_CRCPAD;
    config.CRCPadCtrl = ETH_CRC_PAD_INSERT;
    config.Length = buffer.len;
    config.TxBuffer = &buffer;

    // 单段帧只用当前描述符；HAL 启动 DMA 后会推进环索引。
    index = heth.TxDescList.CurTxDesc;
    desc = (ETH_DMADescTypeDef *)heth.TxDescList.TxDesc[index];
    status = HAL_ETH_Transmit(&heth, &config, ETH_TX_TIMEOUT_MS);
    if ((status != HAL_OK) && ((desc->DESC3 & ETH_DMATXNDESCWBF_OWN) != 0U))
    {
        // DMA 仍占用 tx_buf，保留 busy，由 EtherCat_Initial/BSP_ETH_Init 停机复位后释放。
        return -1;
    }
    if ((status != HAL_OK) || ((desc->DESC3 & ETH_DMATXNDESCWBF_ES) != 0U))
    {
        Len = -1;
    }
    taskENTER_CRITICAL();
    sEthTx.busy = 0U;
    taskEXIT_CRITICAL();
    return Len;
}

/**
 * @brief:  
 * @param:  
 * @retval: 
 * @note:   
**/
int EthRdPacket(void *pBuff)
{
    struct pbuffer *p = NULL;

    if ((pBuff != NULL) && (HAL_ETH_ReadData(&heth, (void **)&p) == HAL_OK) &&
        (p != NULL) && (p->len > 0U) && (p->len <= ETH_RX_FRAME_MAX_BYTES))
    {
        memcpy(pBuff, (uint8_t *)p + offsetof(RxBuffer_t, buff), p->len);
        return (int)p->len;
    }
    return 0;
}

/* USER CODE END 3 */

/************************ (C) COPYRIGHT  *****END OF FILE****/
