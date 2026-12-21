#pragma once

#include <stddef.h>

#include "esp_err.h"
#include "sdkconfig.h"

esp_err_t storage_init(void);

#ifdef CONFIG_APP_ENABLE_PERSISTENT_STORAGE
typedef esp_err_t (*storage_chunk_cb_t)(const char* data, size_t len, void* ctx);

esp_err_t storage_users_add(const char* name, char* id_out, size_t id_out_len);
esp_err_t storage_users_remove(const char* id);
esp_err_t storage_users_read(storage_chunk_cb_t cb, void* ctx);
#endif
