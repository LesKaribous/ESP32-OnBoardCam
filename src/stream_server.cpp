#include <Arduino.h>
#include "esp_camera.h"
#include "img_converters.h"
#include "fb_gfx.h"
#include "stream_server.h"
#include "../include/config.h"

static const char* _STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* _STREAM_BOUNDARY     = "\r\n--" PART_BOUNDARY "\r\n";
static const char* _STREAM_PART         = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

httpd_handle_t stream_httpd = NULL;

static esp_err_t stream_handler(httpd_req_t* req) {
    camera_fb_t* fb      = NULL;
    esp_err_t    res     = ESP_OK;
    size_t       jpg_len = 0;
    uint8_t*     jpg_buf = NULL;
    char         part_buf[64];

    res = httpd_resp_set_type(req, _STREAM_CONTENT_TYPE);
    if (res != ESP_OK) return res;

    while (true) {
        fb = esp_camera_fb_get();
        if (!fb) {
            Serial.println("[Stream] Capture échouée");
            res = ESP_FAIL;
        } else {
            if (fb->width > 400) {
                if (fb->format != PIXFORMAT_JPEG) {
                    bool converted = frame2jpg(fb, 80, &jpg_buf, &jpg_len);
                    esp_camera_fb_return(fb);
                    fb = NULL;
                    if (!converted) {
                        Serial.println("[Stream] Conversion JPEG échouée");
                        res = ESP_FAIL;
                    }
                } else {
                    jpg_len = fb->len;
                    jpg_buf = fb->buf;
                }
            }
        }

        if (res == ESP_OK) {
            size_t hlen = snprintf(part_buf, sizeof(part_buf), _STREAM_PART, jpg_len);
            res = httpd_resp_send_chunk(req, part_buf, hlen);
        }
        if (res == ESP_OK) {
            res = httpd_resp_send_chunk(req, (const char*)jpg_buf, jpg_len);
        }
        if (res == ESP_OK) {
            res = httpd_resp_send_chunk(req, _STREAM_BOUNDARY, strlen(_STREAM_BOUNDARY));
        }

        if (fb) {
            esp_camera_fb_return(fb);
            fb      = NULL;
            jpg_buf = NULL;
        } else if (jpg_buf) {
            free(jpg_buf);
            jpg_buf = NULL;
        }

        if (res != ESP_OK) break;
    }

    return res;
}

void stream_server_start() {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = STREAM_SERVER_PORT;

    httpd_uri_t stream_uri = {
        .uri      = "/",
        .method   = HTTP_GET,
        .handler  = stream_handler,
        .user_ctx = NULL
    };

    if (httpd_start(&stream_httpd, &config) == ESP_OK) {
        httpd_register_uri_handler(stream_httpd, &stream_uri);
        Serial.printf("[Stream] Serveur démarré sur le port %d\n", STREAM_SERVER_PORT);
    } else {
        Serial.println("[Stream] Erreur démarrage serveur");
    }
}

void stream_server_stop() {
    if (stream_httpd) {
        httpd_stop(stream_httpd);
        stream_httpd = NULL;
    }
}
