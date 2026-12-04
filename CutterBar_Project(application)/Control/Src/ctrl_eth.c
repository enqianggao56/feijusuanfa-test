#include "ctrl_eth.h"
#include "eth.h"
#include "dp83848.h"
#include "osal.h"
#include <stddef.h>
#include <string.h>

#define BUFFER_SIZE 1536
#define DMA_POOL __attribute__((section(".D2_SRAM1_2"), aligned(32)))
#define PHY_STATUS 0x10U
#define PHY_LINK_100_FULL 5U

typedef struct RxSlot {
    uint8_t data[BUFFER_SIZE];
    struct RxSlot *next;
    uint16_t length;
    uint8_t owned;
} __attribute__((aligned(32))) RxSlot;

typedef struct {
    uint8_t data[BUFFER_SIZE];
    uint8_t owned;
} __attribute__((aligned(32))) TxSlot;

static DMA_POOL RxSlot rx[ETH_RX_DESC_CNT * 2];
static DMA_POOL TxSlot tx[ETH_TX_DESC_CNT];
static uint32_t phy_addr;
uint64_t eth_deadline_us;
uint32_t eth_tx_errors, eth_rx_errors;

void HAL_ETH_RxAllocateCallback(uint8_t **buffer)
{
    *buffer = NULL;
    for (unsigned i = 0; i < sizeof(rx)/sizeof(rx[0]); ++i) {
        if (!rx[i].owned) {
            rx[i].owned = 1;
            rx[i].next = NULL;
            SCB_InvalidateDCache_by_Addr((uint32_t *)rx[i].data, BUFFER_SIZE);
            *buffer = rx[i].data;
            break;
        }
    }
}

/* HAL calls after OWN clears. Keep each fragment leased until ReadData returns. */
void HAL_ETH_RxLinkCallback(void **start, void **end, uint8_t *buffer, uint16_t len)
{
    RxSlot *slot = (RxSlot *)buffer;
    slot->length = len;
    if (len <= BUFFER_SIZE)
        SCB_InvalidateDCache_by_Addr((uint32_t *)buffer, (len + 31U) & ~31U);
    if (*start)
        ((RxSlot *)*end)->next = slot;
    else
        *start = slot;
    *end = slot;
}

int EthRdPacket(void *frame, int capacity)
{
    void *packet = NULL;
    if (HAL_ETH_ReadData(&heth, &packet) != HAL_OK || !packet)
        return 0;
    int count = 0;
    int valid = !(heth.RxDescList.pRxLastRxDesc & ETH_DMARXNDESCWBF_ES);
    for (RxSlot *slot = packet; slot; slot = slot->next) {
        if (slot->length > BUFFER_SIZE || slot->length > capacity - count)
            valid = 0;
        if (valid) {
            memcpy((uint8_t *)frame + count, slot->data, slot->length);
            count += slot->length;
        }
        slot->owned = 0;
    }
    if (!valid)
        ++eth_rx_errors;
    return valid ? count : 0;
}

void HAL_ETH_TxFreeCallback(uint32_t *packet)
{
    /* Only ReleaseTxPacket calls this, after DMA clears descriptor OWN. */
    if (heth.Init.TxDesc[heth.TxDescList.releaseIndex].DESC3 & ETH_DMATXNDESCWBF_ES)
        ++eth_tx_errors;
    ((TxSlot *)packet)->owned = 0;
}

int EthWrPacket(void *frame, int length)
{
    HAL_ETH_ReleaseTxPacket(&heth);
    if (length > 0 && length <= BUFFER_SIZE) {
        for (unsigned i = 0; i < ETH_TX_DESC_CNT; ++i) {
            if (tx[i].owned)
                continue;
            ETH_BufferTypeDef buffer = {0};
            ETH_TxPacketConfig config = {0};
            memcpy(tx[i].data, frame, length);
            SCB_CleanDCache_by_Addr((uint32_t *)tx[i].data, (length + 31) & ~31);
            buffer.buffer = tx[i].data;
            buffer.len = length;
            config.Attributes = ETH_TX_PACKETS_FEATURES_CRCPAD;
            config.CRCPadCtrl = ETH_CRC_PAD_INSERT;
            config.Length = length;
            config.TxBuffer = &buffer;
            config.pData = &tx[i];
            if (eth_deadline_us && osal_monotonic_us() >= eth_deadline_us)
                break;
            tx[i].owned = 1;
            if (HAL_ETH_Transmit_IT(&heth, &config) == HAL_OK)
                return length;
            tx[i].owned = 0;
            break;
        }
    }
    ++eth_tx_errors;
    return -1;
}

static void start_status_read(void)
{
    uint32_t command = ETH->MACMDIOAR & ETH_MACMDIOAR_CR;
    ETH->MACMDIOAR = command | (phy_addr << 21) | (PHY_STATUS << 16) |
                     ETH_MACMDIOAR_MOC_RD | ETH_MACMDIOAR_MB;
}

int eth_link_sample(void)
{
    /* Consume the preceding cycle's PHY status, launch the next read. */
    if (ETH->MACMDIOAR & ETH_MACMDIOAR_MB)
        return 0;
    uint32_t status = ETH->MACMDIODR;
    start_status_read();
    return (status & 7U) == PHY_LINK_100_FULL;
}

int EtherCat_Initial(void)
{
    ETH_MACConfigTypeDef mac;
    uint32_t id1, id2, status;
    MX_ETH_Init();
    HAL_GPIO_WritePin(ETH_NRST_GPIO_Port, ETH_NRST_Pin, GPIO_PIN_RESET);
    HAL_Delay(50);
    HAL_GPIO_WritePin(ETH_NRST_GPIO_Port, ETH_NRST_Pin, GPIO_PIN_SET);
    HAL_Delay(50);
    HAL_ETH_SetMDIOClockRange(&heth);
    for (phy_addr = 0; phy_addr < 32; ++phy_addr) {
        if (HAL_ETH_ReadPHYRegister(&heth, phy_addr, DP83848_PHYI1R, &id1) == HAL_OK &&
            HAL_ETH_ReadPHYRegister(&heth, phy_addr, DP83848_PHYI2R, &id2) == HAL_OK &&
            id1 == 0x2000 && (id2 & 0xfff0U) == 0x5c90)
            break;
    }
    if (phy_addr == 32)
        return 0;
    uint32_t start = HAL_GetTick();
    do {
        if (HAL_ETH_ReadPHYRegister(&heth, phy_addr, PHY_STATUS, &status) != HAL_OK)
            return 0;
        if ((status & 7U) == PHY_LINK_100_FULL)
            break;
        HAL_Delay(10);
    } while (HAL_GetTick() - start < 5000);
    if ((status & 7U) != PHY_LINK_100_FULL || HAL_ETH_GetMACConfig(&heth, &mac) != HAL_OK)
        return 0;
    mac.DuplexMode = ETH_FULLDUPLEX_MODE;
    mac.Speed = ETH_SPEED_100M;
    if (HAL_ETH_SetMACConfig(&heth, &mac) != HAL_OK || HAL_ETH_Start(&heth) != HAL_OK)
        return 0;
    start_status_read();
    return 1;
}
