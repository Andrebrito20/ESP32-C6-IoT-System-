#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "esp_err.h"
#include "esp_log.h"

#include "DHT20.h"

/* ---- I2C helper functions ---- */
esp_err_t DHT20_read_status(uint8_t *config, i2c_master_dev_handle_t *dev_handle)
{
    uint8_t data = 0x71;
    return i2c_master_transmit_receive(*dev_handle, &data, DHT20_SIZE, config, DHT20_SIZE, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
}

esp_err_t DHT20_read_temp(uint8_t *temp, i2c_master_dev_handle_t *dev_handle)
{
    uint8_t data[3] = {0xAC, 0x33, 0x00};
    i2c_master_transmit(*dev_handle, data, DHT20_SIZE * 3, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);

    uint8_t config_buffer;
    vTaskDelay(pdMS_TO_TICKS(80));
    do
    {
        esp_err_t ret = i2c_master_receive(*dev_handle, &config_buffer, DHT20_SIZE, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
        if (ret != ESP_OK)
        {
            return ret;
        }

    } while (config_buffer & 0x80);

    esp_err_t ret = i2c_master_receive(*dev_handle, temp, DHT20_SIZE * 7, I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);

    if (ret != ESP_OK)
    {
        return ret;
    }

    return ESP_OK;
}

/* ---- I2C bus/device initialization ---- */
void i2c_master_init(i2c_master_bus_handle_t *bus_handle, i2c_master_dev_handle_t *dev_handle)
{
    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_MASTER_NUM,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, bus_handle));

    i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = DHT20_ADDR,
        .scl_speed_hz = I2C_MASTER_FREQ_HZ,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(*bus_handle, &dev_config, dev_handle));
}

void i2c_de_initialized(i2c_master_bus_handle_t *bus_handle, i2c_master_dev_handle_t *dev_handle)
{
    ESP_ERROR_CHECK(i2c_master_bus_rm_device(*dev_handle));
    ESP_ERROR_CHECK(i2c_del_master_bus(*bus_handle));
    ESP_LOGI(TAG_SENSOR, "I2C de-initialized successfully");
}