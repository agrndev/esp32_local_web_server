#include <string.h>

#include "esp_event.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "mdns.h"
#include "nvs_flash.h"
#include "sdkconfig.h"
#include "storage.h"
#include "web_server.h"

static void init_nvs(void) {
  esp_err_t nvs_err = nvs_flash_init();
  if (nvs_err == ESP_ERR_NVS_NO_FREE_PAGES ||
      nvs_err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    nvs_err = nvs_flash_init();
  }
  ESP_ERROR_CHECK(nvs_err);
}

static void init_wifi(void) {
  ESP_ERROR_CHECK(esp_netif_init());
  esp_netif_create_default_wifi_ap();
  wifi_init_config_t init_config = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&init_config));
  wifi_config_t ap_config = {
      .ap = {
          .ssid = CONFIG_APP_WIFI_SSID,
          .password = CONFIG_APP_WIFI_PASS,
          .max_connection = CONFIG_APP_WIFI_MAX_CONNECTION,
          .authmode = (strlen(CONFIG_APP_WIFI_PASS) == 0) ? WIFI_AUTH_OPEN
                                                          : WIFI_AUTH_WPA2_PSK,
      }};
  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
  ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap_config));
  ESP_ERROR_CHECK(esp_wifi_start());
#if CONFIG_IDF_TARGET_ESP32C3
  ESP_ERROR_CHECK(esp_wifi_set_max_tx_power(34));
#endif
}

static void init_mdns(void) {
  ESP_ERROR_CHECK(mdns_init());
  ESP_ERROR_CHECK(mdns_hostname_set(CONFIG_APP_MDNS_HOSTNAME));
  ESP_ERROR_CHECK(
      mdns_service_add("esp32-web-server", "_http", "_tcp", 80, NULL, 0));
}

void app_main(void) {
  ESP_ERROR_CHECK(esp_event_loop_create_default());
  init_nvs();
  ESP_ERROR_CHECK(storage_init());
  init_wifi();
  init_mdns();
  ESP_ERROR_CHECK(web_server_init());
}
