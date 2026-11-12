#ifndef SHT_30
#define SHT_30
#include "stm32f1xx_hal.h"

#define SHT_address (0x44<<1)

typedef struct {
		float temperature;
		float humidity;
} sht30_data;

typedef enum  {
		SHT_OK = 0,
		SHT_ERROR_TX,
		SHT_ERROR_RX,
		SHT_ERROR_CRC
} sht30_status;

sht30_status SHT30_Receive(sht30_data *data);

#endif
