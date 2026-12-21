#include "storage.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "cJSON.h"
#include "esp_spiffs.h"

#ifdef CONFIG_APP_ENABLE_PERSISTENT_STORAGE

#define DATA_FILE_PATH "/persistent/" CONFIG_APP_PERSIST_FILE_NAME
#define FILE_CHUNK_SIZE 4096

static cJSON* load_users_json(void) {
  FILE* f = fopen(DATA_FILE_PATH, "rb");
  if (!f) return cJSON_CreateObject();

  fseek(f, 0, SEEK_END);
  long len = ftell(f);
  fseek(f, 0, SEEK_SET);

  if (len <= 0) {
    fclose(f);
    return cJSON_CreateObject();
  }

  char* data = malloc(len + 1);
  if (!data) {
    fclose(f);
    return NULL;
  }

  size_t n = fread(data, 1, len, f);
  data[n] = '\0';
  fclose(f);

  cJSON* root = cJSON_Parse(data);
  free(data);

  if (!root || !cJSON_IsObject(root)) {
    if (root) cJSON_Delete(root);
    return cJSON_CreateObject();
  }
  return root;
}

static esp_err_t save_users_json(cJSON* root) {
  char* rendered = cJSON_PrintUnformatted(root);
  if (!rendered) return ESP_FAIL;

  FILE* f = fopen(DATA_FILE_PATH, "w");
  if (!f) {
    free(rendered);
    return ESP_FAIL;
  }

  fprintf(f, "%s\n", rendered);
  fclose(f);
  free(rendered);
  return ESP_OK;
}

static bool persistent_file_exists(void) {
  struct stat st;
  return stat(DATA_FILE_PATH, &st) == 0;
}

static void create_persistent_file(void) {
  FILE* f = fopen(DATA_FILE_PATH, "w");
  if (f == NULL) return;
  fprintf(f, "{\"0\":{\"name\":\"Admin\"}}\n");
  fclose(f);
}

esp_err_t storage_init(void) {
  esp_vfs_spiffs_conf_t spiffs_config = {.base_path = "/persistent",
                                         .partition_label = "storage",
                                         .max_files = 2,
                                         .format_if_mount_failed = true};
  esp_err_t err = esp_vfs_spiffs_register(&spiffs_config);
  if (err != ESP_OK) return err;

  if (!persistent_file_exists()) create_persistent_file();
  return ESP_OK;
}

esp_err_t storage_users_add(const char* name, char* id_out, size_t id_out_len) {
  cJSON* users = load_users_json();
  if (!users) return ESP_ERR_NO_MEM;

  int max_id = -1;
  cJSON* entry = NULL;
  cJSON_ArrayForEach(entry, users) {
    if (entry->string) {
      int current_id = atoi(entry->string);
      if (current_id > max_id) max_id = current_id;
    }
  }

  char next_id[16];
  snprintf(next_id, sizeof(next_id), "%d", max_id + 1);

  cJSON* user_obj = cJSON_CreateObject();
  if (!user_obj) {
    cJSON_Delete(users);
    return ESP_ERR_NO_MEM;
  }
  cJSON_AddStringToObject(user_obj, "name", name);
  cJSON_AddItemToObject(users, next_id, user_obj);

  esp_err_t err = save_users_json(users);
  cJSON_Delete(users);

  if (err == ESP_OK && id_out) {
    strncpy(id_out, next_id, id_out_len - 1);
    id_out[id_out_len - 1] = '\0';
  }
  return err;
}

esp_err_t storage_users_remove(const char* id) {
  cJSON* users = load_users_json();
  if (!users) return ESP_ERR_NO_MEM;

  if (!cJSON_HasObjectItem(users, id)) {
    cJSON_Delete(users);
    return ESP_ERR_NOT_FOUND;
  }

  cJSON_DeleteItemFromObjectCaseSensitive(users, id);
  esp_err_t err = save_users_json(users);
  cJSON_Delete(users);
  return err;
}

esp_err_t storage_users_read(storage_chunk_cb_t cb, void* ctx) {
  FILE* f = fopen(DATA_FILE_PATH, "rb");
  if (!f) return ESP_ERR_NOT_FOUND;

  char* chunk = malloc(FILE_CHUNK_SIZE);
  if (!chunk) {
    fclose(f);
    return ESP_ERR_NO_MEM;
  }

  esp_err_t err = ESP_OK;
  size_t n;
  while ((n = fread(chunk, 1, FILE_CHUNK_SIZE, f)) > 0) {
    if (cb(chunk, n, ctx) != ESP_OK) {
      err = ESP_FAIL;
      break;
    }
  }

  free(chunk);
  fclose(f);
  return err;
}

#else

esp_err_t storage_init(void) { return ESP_OK; }

#endif
