#include "http_client.h"

#include "esp8266.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HTTP_BUF_SIZE 4096

static char s_http_buf[HTTP_BUF_SIZE];

/* 大小写不敏感地查找子串(响应文本量小, 逐个字符比较即可) */
static const char *stristr(const char *haystack, const char *needle)
{
  size_t nlen = strlen(needle);
  for (; *haystack != '\0'; haystack++)
  {
    size_t i;
    for (i = 0; i < nlen; i++)
    {
      char a = haystack[i];
      char b = needle[i];
      if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
      if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
      if (a != b) break;
    }
    if (i == nlen) return haystack;
  }
  return NULL;
}

/* 原地解码 chunked, 返回 body 长度 */
static uint16_t dechunk(char *body)
{
  char *src = body;
  char *dst = body;

  while (*src != '\0')
  {
    char *nl = strstr(src, "\r\n");
    unsigned long sz;

    if (nl == NULL)
    {
      break;
    }
    *nl = '\0';
    sz = strtoul(src, NULL, 16);
    src = nl + 2;

    if (sz == 0)
    {
      *dst = '\0';
      return (uint16_t)(dst - body);
    }
    if (sz > HTTP_BUF_SIZE)
    {
      break;
    }

    memmove(dst, src, sz);
    dst += sz;
    src += sz;
    if (src[0] == '\r' && src[1] == '\n')
    {
      src += 2;
    }
    else if (*src != '\0')
    {
      src++;
    }
  }

  *dst = '\0';
  return (uint16_t)(dst - body);
}

uint8_t http_get_body(const char *host, uint16_t port, const char *path,
                      char **body, uint16_t *body_len, uint32_t timeout_ms)
{
  const char *hdr_end;
  const char *cl;
  char *bstart;
  size_t total;

  *body = NULL;
  *body_len = 0;

  if (!esp8266_http_get(host, port, path, s_http_buf, HTTP_BUF_SIZE, timeout_ms, 900))
  {
    return 0;
  }

  hdr_end = strstr(s_http_buf, "\r\n\r\n");
  if (hdr_end == NULL)
  {
    return 0;
  }

  /* 状态行: HTTP/1.1 200 ... */
  if (strncmp(s_http_buf + 9, "200", 3) != 0)
  {
    return 0;
  }

  bstart = (char *)hdr_end + 4;
  total = strlen(bstart);

  if (stristr(s_http_buf, "chunked") != NULL)
  {
    *body_len = dechunk(bstart);
  }
  else
  {
    cl = stristr(s_http_buf, "content-length:");
    if (cl != NULL)
    {
      unsigned long n = strtoul(cl + 15, NULL, 10);
      if (n < total)
      {
        total = (size_t)n;
      }
      bstart[total] = '\0';
    }
    *body_len = (uint16_t)total;
  }

  *body = bstart;
  return 1;
}
