#include "app_ui.h"

#include "app_config.h"
#include "app_time.h"
#include "app_weather.h"
#include "font_chs_16.h"

#include "lvgl.h"

#include <stdio.h>
#include <string.h>

#define PAGE_NUM 3
#define SCR_W    240
#define SCR_H    320

/* ------------------------------------------------------------------ */
/* 主题调色板                                                           */
/* ------------------------------------------------------------------ */

typedef struct
{
  lv_color_t bg0, bg1;          /* 背景渐变 */
  lv_color_t time_c, sec_c, date_c;
  lv_color_t card_c, card_border;
  lv_color_t icon_fg, icon_accent;
  lv_color_t text_c;
  lv_color_t dot_c, dot_act_c;
} palette_t;

typedef struct
{
  lv_obj_t *tile;
  lv_obj_t *time;
  lv_obj_t *sec;
  lv_obj_t *date;
  lv_obj_t *card;
  lv_obj_t *icon_box;
  lv_obj_t *city;
  lv_obj_t *temp;
  lv_obj_t *degree;
  lv_obj_t *desc;
  lv_obj_t *updated;
  palette_t pal;
} theme_page_t;

static lv_obj_t *s_boot_scr;
static lv_obj_t *s_boot_spin;
static lv_obj_t *s_boot_label;

static lv_obj_t *s_tv;
static lv_obj_t *s_dots[PAGE_NUM];
static theme_page_t s_pages[PAGE_NUM];

static uint8_t  s_ui_ready = 0;
static int      s_last_second = -1;
static uint8_t  s_last_weather_seq = 0xFF;

static const char *s_weekday_cn[7] = {"日", "一", "二", "三", "四", "五", "六"};

/* ------------------------------------------------------------------ */
/* 小工具                                                               */
/* ------------------------------------------------------------------ */

static lv_obj_t *mk_circle(lv_obj_t *parent, int x, int y, int d, lv_color_t c, lv_opa_t opa)
{
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_size(o, d, d);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_style_bg_color(o, c, 0);
  lv_obj_set_style_bg_opa(o, opa, 0);
  lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);
  return o;
}

static lv_obj_t *mk_round_rect(lv_obj_t *parent, int x, int y, int w, int h,
                               int r, lv_color_t c, lv_opa_t opa)
{
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_size(o, w, h);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_style_bg_color(o, c, 0);
  lv_obj_set_style_bg_opa(o, opa, 0);
  lv_obj_set_style_radius(o, r, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);
  return o;
}

static lv_obj_t *mk_line(lv_obj_t *parent, const lv_point_t *pts, uint16_t n,
                         lv_color_t c, uint8_t w)
{
  lv_obj_t *o = lv_line_create(parent);
  lv_line_set_points(o, pts, n);
  lv_obj_set_style_line_color(o, c, 0);
  lv_obj_set_style_line_width(o, w, 0);
  lv_obj_set_style_line_rounded(o, true, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);
  return o;
}

/* ------------------------------------------------------------------ */
/* 天气图标(纯 LVGL 图元绘制, 48x48)                                    */
/* ------------------------------------------------------------------ */

static const lv_point_t s_sun_rays[8][2] =
{
  {{24, 2}, {24, 7}}, {{24, 33}, {24, 38}},
  {{11, 20}, {6, 20}}, {{37, 20}, {42, 20}},
  {{13, 9}, {10, 6}}, {{35, 9}, {38, 6}},
  {{13, 31}, {10, 34}}, {{35, 31}, {38, 34}}
};

static const lv_point_t s_rain[3][2] = {{{14, 40}, {11, 46}}, {{23, 40}, {20, 46}}, {{32, 40}, {29, 46}}};
static const lv_point_t s_snow[3][2] = {{{12, 42}, {16, 46}}, {{16, 42}, {12, 46}}, {{24, 44}, {28, 44}}};
static const lv_point_t s_bolt[6]    = {{31, 32}, {22, 40}, {27, 40}, {23, 47}, {33, 38}, {27, 38}};
static const lv_point_t s_fog[3][2]  = {{{10, 38}, {38, 38}}, {{13, 42}, {35, 42}}, {{16, 46}, {32, 46}}};

static void icon_cloud(lv_obj_t *box, lv_color_t c, int16_t off)
{
  mk_circle(box, 13 + off, 22, 14, c, LV_OPA_COVER);
  mk_circle(box, 21 + off, 18, 17, c, LV_OPA_COVER);
  mk_circle(box, 31 + off, 23, 12, c, LV_OPA_COVER);
  mk_round_rect(box, 11 + off, 27, 26, 9, 4, c, LV_OPA_COVER);
}

static void icon_build(lv_obj_t *box, wicon_t ic, lv_color_t fg, lv_color_t accent, lv_color_t bg)
{
  lv_obj_clean(box);

  switch (ic)
  {
    case WICON_SUN:
      mk_circle(box, 16, 12, 16, fg, LV_OPA_COVER);
      for (int i = 0; i < 8; i++)
      {
        mk_line(box, s_sun_rays[i], 2, fg, 2);
      }
      break;

    case WICON_MOON:
      mk_circle(box, 15, 11, 18, fg, LV_OPA_COVER);
      /* 用背景色"挖"出月牙 */
      {
        lv_obj_t *cut = lv_obj_create(box);
        lv_obj_remove_style_all(cut);
        lv_obj_set_size(cut, 17, 17);
        lv_obj_set_pos(cut, 20, 10);
        lv_obj_set_style_bg_color(cut, bg, 0);
        lv_obj_set_style_bg_opa(cut, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(cut, LV_RADIUS_CIRCLE, 0);
        lv_obj_clear_flag(cut, LV_OBJ_FLAG_CLICKABLE);
      }
      break;

    case WICON_CLOUD:
      icon_cloud(box, fg, 0);
      break;

    case WICON_RAIN:
      icon_cloud(box, fg, 0);
      for (int i = 0; i < 3; i++)
      {
        mk_line(box, s_rain[i], 2, accent, 2);
      }
      break;

    case WICON_SNOW:
      icon_cloud(box, fg, 0);
      for (int i = 0; i < 3; i++)
      {
        mk_line(box, s_snow[i], 2, accent, 2);
      }
      break;

    case WICON_THUNDER:
      icon_cloud(box, fg, 0);
      mk_line(box, s_bolt, 6, accent, 2);
      break;

    case WICON_FOG:
      icon_cloud(box, fg, -2);
      for (int i = 0; i < 3; i++)
      {
        mk_line(box, s_fog[i], 2, accent, 2);
      }
      break;
  }
}

/* ------------------------------------------------------------------ */
/* 各主题装饰                                                            */
/* ------------------------------------------------------------------ */

static void decor_midnight(lv_obj_t *tile, lv_color_t bg)
{
  /* 星星 */
  static const struct { int x, y, d; lv_opa_t opa; } stars[] =
  {
    {18, 26, 2, 160}, {36, 44, 2, 110}, {150, 18, 2, 180}, {212, 34, 2, 130},
    {96, 16, 2, 100}, {200, 64, 2, 150}, {40, 92, 2, 120}, {120, 110, 2, 90},
    {62, 58, 3, 90},  {182, 100, 2, 80}
  };
  for (size_t i = 0; i < sizeof(stars) / sizeof(stars[0]); i++)
  {
    mk_circle(tile, stars[i].x, stars[i].y, stars[i].d, lv_color_hex(0xFFFFFF), stars[i].opa);
  }

  /* 月亮(右上角) */
  mk_circle(tile, 180, 26, 24, lv_color_hex(0xF2F6FF), LV_OPA_COVER);
  mk_circle(tile, 176, 22, 22, bg, LV_OPA_COVER);
}

static void decor_dawn(lv_obj_t *tile, lv_color_t bg)
{
  (void)bg;
  /* 太阳与装饰圆 */
  mk_circle(tile, 168, 30, 64, lv_color_hex(0xFFD27D), 60);
  mk_circle(tile, 174, 36, 44, lv_color_hex(0xFFD27D), 180);
  mk_circle(tile, 24, 66, 12, lv_color_hex(0xFFC7A8), 110);
  mk_circle(tile, 208, 122, 8, lv_color_hex(0xFFB088), 90);
  mk_circle(tile, 70, 140, 6, lv_color_hex(0xFFE0B2), 120);
}

static void decor_aurora(lv_obj_t *tile)
{
  /* 极光弧带 */
  static const struct { int x, y, w, h, sw, a0, a1; uint32_t color; lv_opa_t opa; } arcs[] =
  {
    {-30, 190, 170, 170, 16, 180, 300, 0x00E5FF, 90},
    {90, 175, 150, 150, 14, 240, 350, 0x4DFFC8, 80},
    {20, 235, 130, 130, 12, 200, 330, 0xB388FF, 80}
  };

  for (size_t i = 0; i < sizeof(arcs) / sizeof(arcs[0]); i++)
  {
    lv_obj_t *arc = lv_arc_create(tile);
    lv_obj_set_size(arc, arcs[i].w, arcs[i].h);
    lv_obj_set_pos(arc, arcs[i].x, arcs[i].y);
    lv_arc_set_bg_angles(arc, arcs[i].a0, arcs[i].a1);
    lv_arc_set_value(arc, 100);
    lv_obj_set_style_arc_color(arc, lv_color_hex(arcs[i].color), LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, arcs[i].sw, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(arc, arcs[i].opa, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(arc, true, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(arc, LV_OPA_TRANSP, LV_PART_INDICATOR);
    lv_obj_set_style_opa(arc, LV_OPA_TRANSP, LV_PART_KNOB);
    lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
  }

  static const struct { int x, y, d; lv_opa_t opa; } stars[] =
  {
    {30, 30, 2, 120}, {200, 20, 2, 140}, {150, 60, 2, 90}, {80, 90, 2, 110}
  };
  for (size_t i = 0; i < sizeof(stars) / sizeof(stars[0]); i++)
  {
    mk_circle(tile, stars[i].x, stars[i].y, stars[i].d, lv_color_hex(0xFFFFFF), stars[i].opa);
  }
}

/* ------------------------------------------------------------------ */
/* 页面构建                                                             */
/* ------------------------------------------------------------------ */

static void page_set_palette(int i, palette_t *p)
{
  if (i == 0)   /* 午夜星辰 */
  {
    p->bg0 = lv_color_hex(0x0B1E3A); p->bg1 = lv_color_hex(0x16324F);
    p->time_c = lv_color_hex(0xF2F7FF); p->sec_c = lv_color_hex(0x8FB6D9);
    p->date_c = lv_color_hex(0xA9C6E2);
    p->card_c = lv_color_hex(0x0F2A48); p->card_border = lv_color_hex(0x3B5C82);
    p->icon_fg = lv_color_hex(0xCFE4FF); p->icon_accent = lv_color_hex(0x6FC7FF);
    p->text_c = lv_color_hex(0xAFCBE6);
    p->dot_c = lv_color_hex(0xFFFFFF); p->dot_act_c = lv_color_hex(0x6FC7FF);
  }
  else if (i == 1)   /* 奶油晨曦 */
  {
    p->bg0 = lv_color_hex(0xFFF6E7); p->bg1 = lv_color_hex(0xFFE3B3);
    p->time_c = lv_color_hex(0x5D4037); p->sec_c = lv_color_hex(0xA1887F);
    p->date_c = lv_color_hex(0x795548);
    p->card_c = lv_color_hex(0xFFFFFF); p->card_border = lv_color_hex(0xF0D9B5);
    p->icon_fg = lv_color_hex(0xFFA94D); p->icon_accent = lv_color_hex(0x4FC3F7);
    p->text_c = lv_color_hex(0x6D4C41);
    p->dot_c = lv_color_hex(0x6D4C41); p->dot_act_c = lv_color_hex(0xFF8A5C);
  }
  else   /* 霓虹极光 */
  {
    p->bg0 = lv_color_hex(0x070B18); p->bg1 = lv_color_hex(0x121A33);
    p->time_c = lv_color_hex(0xE9FFFB); p->sec_c = lv_color_hex(0x7FB8C9);
    p->date_c = lv_color_hex(0x9FD8C7);
    p->card_c = lv_color_hex(0x0D1730); p->card_border = lv_color_hex(0x2E4A6B);
    p->icon_fg = lv_color_hex(0xBFF7E3); p->icon_accent = lv_color_hex(0x00E5FF);
    p->text_c = lv_color_hex(0xB7D9CE);
    p->dot_c = lv_color_hex(0xFFFFFF); p->dot_act_c = lv_color_hex(0x4DFFC8);
  }
}

static void page_build(int i)
{
  theme_page_t *pg = &s_pages[i];
  palette_t *p = &pg->pal;

  page_set_palette(i, p);

  pg->tile = lv_tileview_add_tile(s_tv, 0, (uint8_t)i, LV_DIR_VER);
  lv_obj_set_style_bg_color(pg->tile, p->bg0, 0);
  lv_obj_set_style_bg_grad_color(pg->tile, p->bg1, 0);
  lv_obj_set_style_bg_grad_dir(pg->tile, LV_GRAD_DIR_VER, 0);
  lv_obj_set_style_bg_opa(pg->tile, LV_OPA_COVER, 0);

  if (i == 0) decor_midnight(pg->tile, p->bg0);
  else if (i == 1) decor_dawn(pg->tile, p->bg0);
  else decor_aurora(pg->tile);

  /* 大时钟 */
  pg->time = lv_label_create(pg->tile);
  lv_obj_set_style_text_font(pg->time, &lv_font_montserrat_48, 0);
  lv_obj_set_style_text_color(pg->time, p->time_c, 0);
  lv_label_set_text(pg->time, "--:--");
  lv_obj_align(pg->time, LV_ALIGN_CENTER, 0, -70);

  /* 秒 */
  pg->sec = lv_label_create(pg->tile);
  lv_obj_set_style_text_font(pg->sec, &lv_font_montserrat_20, 0);
  lv_obj_set_style_text_color(pg->sec, p->sec_c, 0);
  lv_label_set_text(pg->sec, "--");
  lv_obj_align_to(pg->sec, pg->time, LV_ALIGN_OUT_RIGHT_MID, 4, -12);

  /* 日期 */
  pg->date = lv_label_create(pg->tile);
  lv_obj_set_style_text_font(pg->date, &lv_font_chs_16, 0);
  lv_obj_set_style_text_color(pg->date, p->date_c, 0);
  lv_label_set_text(pg->date, "");
  lv_obj_align(pg->date, LV_ALIGN_CENTER, 0, -8);

  /* 天气卡片 */
  pg->card = lv_obj_create(pg->tile);
  lv_obj_remove_style_all(pg->card);
  lv_obj_set_size(pg->card, 212, 104);
  lv_obj_set_pos(pg->card, 14, 202);
  lv_obj_set_style_bg_color(pg->card, p->card_c, 0);
  lv_obj_set_style_bg_opa(pg->card, 120, 0);
  lv_obj_set_style_radius(pg->card, 14, 0);
  lv_obj_set_style_border_color(pg->card, p->card_border, 0);
  lv_obj_set_style_border_width(pg->card, 1, 0);
  lv_obj_set_style_border_opa(pg->card, 180, 0);
  lv_obj_clear_flag(pg->card, LV_OBJ_FLAG_CLICKABLE);

  pg->city = lv_label_create(pg->card);
  lv_obj_set_style_text_font(pg->city, &lv_font_chs_16, 0);
  lv_obj_set_style_text_color(pg->city, p->text_c, 0);
  lv_label_set_text(pg->city, APP_CITY_NAME);
  lv_obj_set_pos(pg->city, 16, 8);

  pg->updated = lv_label_create(pg->card);
  lv_obj_set_style_text_font(pg->updated, &lv_font_chs_16, 0);
  lv_obj_set_style_text_color(pg->updated, p->text_c, 0);
  lv_label_set_text(pg->updated, "--:--");
  lv_obj_align(pg->updated, LV_ALIGN_TOP_RIGHT, -16, 8);

  pg->icon_box = lv_obj_create(pg->card);
  lv_obj_remove_style_all(pg->icon_box);
  lv_obj_set_size(pg->icon_box, 48, 48);
  lv_obj_set_pos(pg->icon_box, 16, 32);
  lv_obj_clear_flag(pg->icon_box, LV_OBJ_FLAG_CLICKABLE);

  pg->temp = lv_label_create(pg->card);
  lv_obj_set_style_text_font(pg->temp, &lv_font_montserrat_36, 0);
  lv_obj_set_style_text_color(pg->temp, p->time_c, 0);
  lv_label_set_text(pg->temp, "--");
  lv_obj_set_pos(pg->temp, 76, 24);

  pg->degree = mk_circle(pg->card, 0, 0, 7, p->time_c, LV_OPA_COVER);
  lv_obj_align_to(pg->degree, pg->temp, LV_ALIGN_TOP_RIGHT, 1, 0);

  pg->desc = lv_label_create(pg->card);
  lv_obj_set_style_text_font(pg->desc, &lv_font_chs_16, 0);
  lv_obj_set_style_text_color(pg->desc, p->text_c, 0);
  lv_label_set_text(pg->desc, "");
  lv_obj_set_pos(pg->desc, 76, 68);

  icon_build(pg->icon_box, WICON_CLOUD, p->icon_fg, p->icon_accent, p->card_c);
}

/* ------------------------------------------------------------------ */
/* 页面指示点                                                           */
/* ------------------------------------------------------------------ */

static void dots_refresh(int cur)
{
  for (int i = 0; i < PAGE_NUM; i++)
  {
    if (i == cur)
    {
      lv_obj_set_style_bg_color(s_dots[i], s_pages[i].pal.dot_act_c, 0);
      lv_obj_set_style_bg_opa(s_dots[i], LV_OPA_COVER, 0);
    }
    else
    {
      lv_obj_set_style_bg_color(s_dots[i], s_pages[i].pal.dot_c, 0);
      lv_obj_set_style_bg_opa(s_dots[i], 60, 0);
    }
  }
}

static void tv_scroll_cb(lv_event_t *e)
{
  lv_obj_t *tv = lv_event_get_target(e);
  int cur = lv_obj_get_scroll_y(tv) / SCR_H;
  if (cur < 0) cur = 0;
  if (cur > PAGE_NUM - 1) cur = PAGE_NUM - 1;
  dots_refresh(cur);
}

/* ------------------------------------------------------------------ */
/* 对外接口                                                             */
/* ------------------------------------------------------------------ */

void app_ui_init(void)
{
  s_boot_scr = lv_obj_create(lv_scr_act());
  lv_obj_set_size(s_boot_scr, SCR_W, SCR_H);
  lv_obj_set_pos(s_boot_scr, 0, 0);
  lv_obj_set_style_bg_color(s_boot_scr, lv_color_hex(0x0D1B2A), 0);
  lv_obj_set_style_bg_grad_color(s_boot_scr, lv_color_hex(0x1B3A5C), 0);
  lv_obj_set_style_bg_grad_dir(s_boot_scr, LV_GRAD_DIR_VER, 0);
  lv_obj_set_style_bg_opa(s_boot_scr, LV_OPA_COVER, 0);
  lv_obj_clear_flag(s_boot_scr, LV_OBJ_FLAG_SCROLLABLE);

  s_boot_spin = lv_spinner_create(s_boot_scr, 900, 70);
  lv_obj_set_size(s_boot_spin, 44, 44);
  lv_obj_align(s_boot_spin, LV_ALIGN_CENTER, 0, -24);
  lv_obj_set_style_arc_color(s_boot_spin, lv_color_hex(0x2C4A70), LV_PART_MAIN);      /* 轨道 */
  lv_obj_set_style_arc_color(s_boot_spin, lv_color_hex(0x6FC7FF), LV_PART_INDICATOR); /* 旋转弧 */
  lv_obj_set_style_arc_width(s_boot_spin, 4, LV_PART_MAIN);
  lv_obj_set_style_arc_rounded(s_boot_spin, true, LV_PART_MAIN);

  s_boot_label = lv_label_create(s_boot_scr);
  lv_obj_set_style_text_font(s_boot_label, &lv_font_chs_16, 0);
  lv_obj_set_style_text_color(s_boot_label, lv_color_hex(0xCFE4FF), 0);
  lv_label_set_text(s_boot_label, "正在连接WiFi...");
  lv_obj_align(s_boot_label, LV_ALIGN_CENTER, 0, 24);
}

void app_ui_boot_msg(const char *msg)
{
  if (s_boot_label != NULL)
  {
    lv_label_set_text(s_boot_label, msg);
  }
}

void app_ui_enter_main(void)
{
  if (s_ui_ready)
  {
    return;
  }

  if (s_boot_scr != NULL)
  {
    lv_obj_del(s_boot_scr);
    s_boot_scr = NULL;
    s_boot_spin = NULL;
    s_boot_label = NULL;
  }

  s_tv = lv_tileview_create(lv_scr_act());

  for (int i = 0; i < PAGE_NUM; i++)
  {
    page_build(i);
  }

  /* 页面指示点 */
  for (int i = 0; i < PAGE_NUM; i++)
  {
    s_dots[i] = mk_circle(lv_scr_act(), 120 + (i - 1) * 18 - 4, SCR_H - 14, 8,
                          s_pages[i].pal.dot_c, 60);
  }

  lv_obj_add_event_cb(s_tv, tv_scroll_cb, LV_EVENT_SCROLL_END, NULL);
  lv_obj_set_tile_id(s_tv, 0, 0, LV_ANIM_OFF);
  dots_refresh(0);

  s_ui_ready = 1;
  s_last_second = -1;
  s_last_weather_seq = 0xFF;
  app_ui_tick();
}

static void layout_time_sec(theme_page_t *pg)
{
  lv_obj_align_to(pg->sec, pg->time, LV_ALIGN_OUT_RIGHT_MID, 4, -12);
}

static void page_set_time(theme_page_t *pg, const app_datetime_t *dt)
{
  lv_label_set_text_fmt(pg->time, "%02d:%02d", dt->hour, dt->minute);
  lv_label_set_text_fmt(pg->sec, "%02d", dt->second);
  layout_time_sec(pg);
}

static void page_set_date(theme_page_t *pg, const app_datetime_t *dt)
{
  const char *wd = s_weekday_cn[dt->weekday % 7];
  lv_label_set_text_fmt(pg->date, "%u月%u日 星期%s", dt->month, dt->day, wd);
}

static void update_weather(void)
{
  const app_weather_t *w = app_weather_get();
  char line[40];

  for (int i = 0; i < PAGE_NUM; i++)
  {
    theme_page_t *pg = &s_pages[i];

    if (w->valid)
    {
      lv_label_set_text_fmt(pg->temp, "%d", w->temp);
      lv_label_set_text_fmt(pg->updated, "更新 %s", w->updated);
      snprintf(line, sizeof(line), "%s 风%ukm/h", w->desc, w->wind);
      lv_label_set_text(pg->desc, line);
      icon_build(pg->icon_box, w->icon, pg->pal.icon_fg, pg->pal.icon_accent, pg->pal.card_c);
    }
    else
    {
      lv_label_set_text(pg->temp, "--");
      lv_label_set_text(pg->updated, "--:--");
      lv_label_set_text(pg->desc, "未连接");
      icon_build(pg->icon_box, WICON_CLOUD, pg->pal.icon_fg, pg->pal.icon_accent, pg->pal.card_c);
    }

    lv_obj_align_to(pg->degree, pg->temp, LV_ALIGN_TOP_RIGHT, 1, 0);
  }
}

void app_ui_tick(void)
{
  app_datetime_t dt;

  if (!s_ui_ready)
  {
    return;
  }

  app_rtc_get_datetime(&dt);

  if ((int)dt.second != s_last_second)
  {
    s_last_second = dt.second;
    for (int i = 0; i < PAGE_NUM; i++)
    {
      if (app_rtc_is_set())
      {
        page_set_time(&s_pages[i], &dt);
        page_set_date(&s_pages[i], &dt);
      }
      else
      {
        lv_label_set_text(s_pages[i].time, "--:--");
        lv_label_set_text(s_pages[i].sec, "--");
        lv_label_set_text(s_pages[i].date, "");
        layout_time_sec(&s_pages[i]);
      }
    }
  }

  if (app_weather_seq() != s_last_weather_seq)
  {
    s_last_weather_seq = app_weather_seq();
    update_weather();
  }
}
