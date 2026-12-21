#include "web_server.h"

#include <string.h>

#include "api.h"
#include "esp_http_server.h"
#include "static_files.h"

static esp_err_t request_handler(httpd_req_t* req) {
  if (strncmp(req->uri, "/api/", 5) == 0)
    return api_handle_request(req);

  return static_files_handle_request(req);
}

esp_err_t web_server_init(void) {
  httpd_handle_t server = NULL;

  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.uri_match_fn = httpd_uri_match_wildcard;

  esp_err_t err = httpd_start(&server, &config);
  if (err != ESP_OK) return err;

  httpd_uri_t uri = {
      .uri = "/*",
      .method = HTTP_ANY,
      .handler = request_handler,
  };
  return httpd_register_uri_handler(server, &uri);
}
