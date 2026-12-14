#ifndef DHT20_h
#define DHT20_h

#include "driver/i2c_types.h" 

static const char *TAG_SENSOR = "DHT20";

/* ---- I2C configuration ---- */
#define I2C_MASTER_SCL_IO 7
#define I2C_MASTER_SDA_IO 6
#define I2C_MASTER_NUM I2C_NUM_0
#define I2C_MASTER_FREQ_HZ 100000
#define I2C_MASTER_TX_BUF_DISABLE 0
#define I2C_MASTER_RX_BUF_DISABLE 0
#define I2C_MASTER_TIMEOUT_MS 1000

/* ---- DHT20 specifics ---- */
#define DHT20_ADDR 0x38
#define DHT20_SIZE 1

esp_err_t DHT20_read_status(uint8_t *config, i2c_master_dev_handle_t *dev_handle);

esp_err_t DHT20_read_temp(uint8_t *temp, i2c_master_dev_handle_t *dev_handle);

void i2c_master_init(i2c_master_bus_handle_t *bus_handle, i2c_master_dev_handle_t *dev_handle);

void i2c_de_initialized(i2c_master_bus_handle_t *bus_handle, i2c_master_dev_handle_t *dev_handle);

#endif