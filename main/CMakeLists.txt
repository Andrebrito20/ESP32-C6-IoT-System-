file(GLOB_RECURSE SOURCES "code/*.c" "main.c")

idf_component_register(SRCS ${SOURCES}
                       PRIV_REQUIRES fatfs esp_driver_i2c esp_timer esp_adc driver esp_wifi nvs_flash esp_https_server mqtt partition_table esp_netif app_update led_strip st7735_driver esp_driver_gpio efuse mbedtls
                       INCLUDE_DIRS "./include/" "."
					   EMBED_TXTFILES "certs/servercert.pem"
                                   "certs/prvtkey.pem"
                                   "certs/mosquitto.org.crt")

fatfs_create_spiflash_image(storage ../storage FLASH_IN_PROJECT)
