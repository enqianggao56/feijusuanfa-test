#ifndef CTRL_ETH_H
#define CTRL_ETH_H
#include <stdint.h>
int EtherCat_Initial(void);
int eth_link_sample(void);
int EthWrPacket(void *frame, int length);
int EthRdPacket(void *frame, int capacity);
/* Sole bus owner sets this absolute monotonic limit, zero outside a cycle. */
extern uint64_t eth_deadline_us;
extern uint32_t eth_tx_errors, eth_rx_errors;
#endif
