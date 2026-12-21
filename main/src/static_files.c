#include "static_files.h"

#include <stdint.h>
#include <string.h>

extern const uint8_t index_html_start[]  asm("_binary_index_html_start");
extern const uint8_t index_html_end[]    asm("_binary_index_html_end");
extern const uint8_t style_css_start[]   asm("_binary_style_css_start");
extern const uint8_t style_css_end[]     asm("_binary_style_css_end");
extern const uint8_t app_js_start[]      asm("_binary_app_js_start");
extern const uint8_t app_js_end[]        asm("_binary_app_js_end");
extern const uint8_t favicon_ico_start[] asm("_binary_favicon_ico_start");
extern const uint8_t favicon_ico_end[]   asm("_binary_favicon_ico_end");

typedef struct {
  const char* uri;
  const char* content_type;
  const uint8_t* start;
  const uint8_t* end;
} embedded_file_t;

static const embedded_file_t static_files[] = {
    {"/", "text/html", index_html_start, index_html_end},
    {"/index.html", "text/html", index_html_start, index_html_end},
    {"/style.css", "text/css", style_css_start, style_css_end},
    {"/app.js", "application/javascript", app_js_start, app_js_end},
    {"/favicon.ico", "image/x-icon", favicon_ico_start, favicon_ico_end},
};

esp_err_t static_files_handle_request(httpd_req_t* req) {
  if (req->method != HTTP_GET) {
    httpd_resp_send_err(req, HTTPD_405_METHOD_NOT_ALLOWED, "Method not allowed");
    return ESP_FAIL;
  }

  const size_t num_files = sizeof(static_files) / sizeof(static_files[0]);
  for (size_t i = 0; i < num_files; i++) {
    if (strcmp(req->uri, static_files[i].uri) == 0) {
      const size_t size = static_files[i].end - static_files[i].start;
      httpd_resp_set_type(req, static_files[i].content_type);
      return httpd_resp_send(req, (const char*)static_files[i].start, size);
    }
  }

  httpd_resp_set_status(req, "303 See Other");
  httpd_resp_set_hdr(req, "Location", "http://192.168.4.1");
  return httpd_resp_send(req, "Page not found. Redirecting to home.", HTTPD_RESP_USE_STRLEN);
}
