#include "sht_30.h"
extern I2C_HandleTypeDef hi2c1;
// The structure of data from sht_30
//buffer[0] = Temperature MSB
//buffer[1] = Temperature LSB
//buffer[2] = Temperature CRC
//
//buffer[3] = Humidity MSB
//buffer[4] = Humidity LSB
//buffer[5] = Humidity CRC


// private function
	static float Transfer_Raw_Data_Temp(uint16_t Temp){

     return (-45.0f + 175.0f * Temp / 65535.0f);
			 
	}
	
	static float Transfer_Raw_Data_Humid(uint16_t Humid){
		
		return (100.0f * Humid / 65535.0f);
		
	}
	
	static sht30_status SHT30_CheckCRC(uint8_t *buffer)
{
    uint8_t crc;

    /* Check temperature CRC */
    crc = 0xFF;

    for (uint8_t i = 0; i < 2; i++)
    {
        crc ^= buffer[i];

        for (uint8_t bit = 0; bit < 8; bit++)
        {
            if (crc & 0x80)
            {
                crc = (crc << 1) ^ 0x31;
            }
            else
            {
                crc <<= 1;
            }
        }
    }

    if (crc != buffer[2])
    {
        return SHT_ERROR_CRC;
    }

    /* Check humidity CRC */
    crc = 0xFF;

    for (uint8_t i = 3; i < 5; i++)
    {
        crc ^= buffer[i];

        for (uint8_t bit = 0; bit < 8; bit++)
        {
            if (crc & 0x80)
            {
                crc = (crc << 1) ^ 0x31;
            }
            else
            {
                crc <<= 1;
            }
        }
    }

    if (crc != buffer[5])
    {
        return SHT_ERROR_CRC;
}

    return SHT_OK;
	}
// public function
sht30_status SHT30_Receive(sht30_data *data)
{	
		uint16_t temperature_temp;
		uint16_t humidity_temp;
		uint8_t command[2] = {0x24, 0x00};
		uint8_t buffer_sht[6];
		
		// Send command to SHT for calling data
		if( HAL_I2C_Master_Transmit(&hi2c1, SHT_address, command, 2, 100) != HAL_OK)
				return SHT_ERROR_TX;
		
		//Delay time for waiting sht30 make data
		HAL_Delay(20);
		
		// Start receive data from SHT_30
		if( HAL_I2C_Master_Receive(&hi2c1, SHT_address, buffer_sht, 6, 100) != HAL_OK)
				return SHT_ERROR_RX;
		
		// Check if CRC ok or not!
		if(SHT30_CheckCRC(buffer_sht) != SHT_OK)
				return SHT_ERROR_CRC;
		
		// Adjust data from sht to main handle variables
		temperature_temp = 
				( (uint16_t)buffer_sht[0]<<8 | buffer_sht[1] );
		
		humidity_temp = 
				( (uint16_t)buffer_sht[3]<<8 | buffer_sht[4] );
		
		// Change from raw data to temperature and humidity
		data->temperature = Transfer_Raw_Data_Temp(temperature_temp);
		data->humidity = Transfer_Raw_Data_Humid(humidity_temp);
		
		return SHT_OK;
}


