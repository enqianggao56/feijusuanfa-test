#include "app_common.h"
#include "app_ethercat.h"
#include "main.h"

TaskHandle_t Ethercat_Process_Handler;
volatile uint32_t csp_release_seq;

void csp_start_task(void)
{
    if (xTaskCreate(ethercat_pdo_process, "CSP", 5120, NULL, 6,
                    &Ethercat_Process_Handler) != pdPASS)
        Error_Handler();
}
