#include "api.h"

#include <stdlib.h>
#include <string.h>

#include "cJSON.h"
#include "sdkconfig.h"
#include "storage.h"

#define MAX_BODY_LEN 2048

typedef struct {
  const char* uri;
  httpd_method_t method;
  esp_err_t (*handler)(httpd_req_t* req);
} api_route_t;

static char* read_req_body(httpd_req_t* req) {
  size_t total = req->content_len;
  if (total == 0 || total > MAX_BODY_LEN) return NULL;

  char* buf = malloc(total + 1);
  if (!buf) return NULL;

  size_t received = 0;
  while (received < total) {
    int ret = httpd_req_recv(req, buf + received, total - received);
    if (ret == HTTPD_SOCK_ERR_TIMEOUT) continue;
    if (ret <= 0) {
      free(buf);
      return NULL;
    }
    received += ret;
  }
  buf[received] = '\0';
  return buf;
}

static esp_err_t send_chunk_cb(const char* data, size_t len, void* ctx) {
  return httpd_resp_send_chunk((httpd_req_t*)ctx, data, len);
}

static esp_err_t api_users_handler(httpd_req_t* req) {
  httpd_resp_set_type(req, "application/json");

  esp_err_t err = storage_users_read(send_chunk_cb, req);
  if (err == ESP_ERR_NOT_FOUND) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "File not found");
    return ESP_FAIL;
  }
  if (err == ESP_ERR_NO_MEM) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Out of memory");
    return ESP_FAIL;
  }
  if (err != ESP_OK) {
    httpd_resp_sendstr_chunk(req, NULL);
    return ESP_FAIL;
  }

  httpd_resp_send_chunk(req, NULL, 0);
  return ESP_OK;
}

static esp_err_t api_users_add_handler(httpd_req_t* req) {
  char* body = read_req_body(req);
  if (!body) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid body");
    return ESP_FAIL;
  }

  cJSON* req_json = cJSON_Parse(body);
  free(body);
  if (!req_json) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid JSON");
    return ESP_FAIL;
  }

  cJSON* name_item = cJSON_GetObjectItemCaseSensitive(req_json, "name");
  if (!cJSON_IsString(name_item) || !name_item->valuestring ||
      strlen(name_item->valuestring) == 0) {
    cJSON_Delete(req_json);
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Missing or empty 'name'");
    return ESP_FAIL;
  }

  char id[16];
  esp_err_t err = storage_users_add(name_item->valuestring, id, sizeof(id));
  cJSON_Delete(req_json);

  if (err != ESP_OK) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR,
                        err == ESP_ERR_NO_MEM ? "Storage error"
                                              : "Failed to save");
    return ESP_FAIL;
  }

  httpd_resp_set_type(req, "application/json");
  char resp[64];
  snprintf(resp, sizeof(resp), "{\"status\":\"ok\",\"id\":\"%s\"}", id);
  return httpd_resp_send(req, resp, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t api_users_remove_handler(httpd_req_t* req) {
  char* body = read_req_body(req);
  if (!body) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid body");
    return ESP_FAIL;
  }

  cJSON* req_json = cJSON_Parse(body);
  free(body);
  if (!req_json) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid JSON");
    return ESP_FAIL;
  }

  cJSON* id_item = cJSON_GetObjectItemCaseSensitive(req_json, "id");
  if (!cJSON_IsString(id_item) || !id_item->valuestring) {
    cJSON_Delete(req_json);
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Missing 'id'");
    return ESP_FAIL;
  }

  esp_err_t err = storage_users_remove(id_item->valuestring);
  cJSON_Delete(req_json);

  if (err == ESP_ERR_NOT_FOUND) {
    httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "User ID not found");
    return ESP_FAIL;
  }

  if (err != ESP_OK) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR,
                        err == ESP_ERR_NO_MEM ? "Storage error"
                                              : "Failed to save");
    return ESP_FAIL;
  }

  httpd_resp_set_type(req, "application/json");
  return httpd_resp_send(req, "{\"status\":\"ok\"}", HTTPD_RESP_USE_STRLEN);
}

static const api_route_t api_routes[] = {
    {"/api/users",        HTTP_GET,  api_users_handler},
    {"/api/users/add",    HTTP_POST, api_users_add_handler},
    {"/api/users/remove", HTTP_POST, api_users_remove_handler},
};

esp_err_t api_handle_request(httpd_req_t* req) {
  const size_t num_routes = sizeof(api_routes) / sizeof(api_routes[0]);
  for (size_t i = 0; i < num_routes; i++) {
    if (strcmp(req->uri, api_routes[i].uri) == 0) {
      if (req->method == api_routes[i].method) {
        return api_routes[i].handler(req);
      }
      httpd_resp_send_err(req, HTTPD_405_METHOD_NOT_ALLOWED, "Method not allowed");
      return ESP_FAIL;
    }
  }

  httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "API endpoint not found");
  return ESP_FAIL;
}
