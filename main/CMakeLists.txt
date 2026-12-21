idf_component_register(
    SRCS "src/main.c"
         "src/web_server.c"
         "src/static_files.c"
         "src/api.c"
         "src/storage.c"
    INCLUDE_DIRS "."
    EMBED_FILES "web/index.html"
                "web/style.css"
                "web/app.js"
                "web/favicon.ico"
    PRIV_REQUIRES esp_event esp_http_server esp_netif esp_wifi espressif__cjson log lwip nvs_flash mdns spiffs)
