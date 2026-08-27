#ifndef __HTTP_CLIENT_H
#define __HTTP_CLIENT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 极简 HTTP/1.1 客户端(基于 ESP8266 AT)。
 *
 * 执行 GET 请求, 解析响应后把 HTTP body 放到静态缓冲区中,
 * 通过 body/body_len 返回。支持 Content-Length 和 chunked 两种编码。
 *
 * 返回 1 表示成功; body 以 '\0' 结尾, 可直接交给 cJSON_Parse。
 */
uint8_t http_get_body(const char *host, uint16_t port, const char *path,
                      char **body, uint16_t *body_len, uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* __HTTP_CLIENT_H */
