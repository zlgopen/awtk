/*
 * font_loader_ft.c
 *
 *  Created on: 2018/12/26
 *      Author: zjm09
 */

#include "tkc/mem.h"
#include "base/bidi.h"
#include "tkc/utils.h"
#include "base/types_def.h"
#include "base/glyph_cache.h"
#include "font_loader/font_loader_unicode.h"
#include "font_loader/font_loader_ft.h"

#if defined(WITH_FT_FONT) && !defined(WITH_HARFBUZZ_DATA_TEXT_SHAPING) && \
    !defined(WITH_HARFBUZZ_TEXT_SHAPING)
#ifdef USE_SYSTEM_FREETYPE
#include <ft2build.h>
#include <freetype/freetype.h>
#include <freetype/ftglyph.h>
#include <freetype/ftpfr.h>
#include <freetype/ftadvanc.h>
#else
#ifdef WIN32
#undef interface
#endif /*WIN32*/
/*3rd/freetype_single_header/freetype.h*/
#include "freetype_single_header/freetype.h"
#endif /*USE_SYSTEM_FREETYPE*/

typedef struct {
  FT_Face face;
  FT_Library library;
} ft_fontinfo;

typedef struct _font_ft_t {
  font_t base;
  ft_fontinfo ft_font;
  glyph_cache_t* cache;
  bool_t mono;
} font_ft_t;

typedef struct _glyph_ft_t {
  glyph_t glyph;
  void* handle;
} glyph_ft_t;

static glyph_ft_t* glyph_ft_create(void) {
  return TKMEM_ZALLOC(glyph_ft_t);
}

static ret_t glyph_ft_destory(glyph_ft_t* g) {
  return_value_if_fail(g != NULL, RET_BAD_PARAMS);

  if (g->handle != NULL) {
    FT_Done_Glyph((FT_Glyph)g->handle);
  }

  TKMEM_FREE(g);

  return RET_OK;
}

static bool_t font_ft_match(font_t* f, const char* name, font_size_t font_size) {
  (void)font_size;
  return (name == NULL || strcmp(name, f->name) == 0);
}

static FT_F26Dot6 font_ft_get_char_size(FT_Face face, font_size_t font_size) {
  float_t pixel_size = font_size;
  long font_height = face != NULL ? face->ascender - face->descender : 0;

  return_value_if_fail(face != NULL && face->units_per_EM > 0 && font_height > 0,
                       (FT_F26Dot6)font_size * 64);

  // stb 将 font_size 视为 ascent-descent 的像素高度，这里换算成等价的 EM 像素。
  pixel_size = ((float_t)font_size * face->units_per_EM) / font_height;

  return (FT_F26Dot6)tk_roundi(pixel_size * 64);
}

static ret_t font_ft_destroy_glyph_data(void* data);

static ret_t font_ft_copy_glyph_data(const FT_Bitmap* bitmap, glyph_t* g) {
  int pitch = 0;
  int rows = 0;
  uint32_t size = 0;
  const uint8_t* src = NULL;

  return_value_if_fail(bitmap != NULL && g != NULL && bitmap->buffer != NULL, RET_BAD_PARAMS);
  return_value_if_fail(bitmap->rows > 0, RET_BAD_PARAMS);

  rows = (int)bitmap->rows;
  pitch = bitmap->pitch;
  src = bitmap->buffer;
  if (pitch < 0) {
    src += (rows - 1) * pitch;
    pitch = -pitch;
  }

  size = (uint32_t)pitch * bitmap->rows;
  return_value_if_fail(size > 0, RET_BAD_PARAMS);

  g->pitch = (uint8_t)pitch;
  g->data = TKMEM_ALLOC(size);
  return_value_if_fail(g->data != NULL, RET_OOM);
  memcpy((void*)g->data, src, size);

  return RET_OK;
}

static ret_t font_ft_get_glyph_impl(font_t* f, uint32_t c, font_size_t font_size, glyph_t* g,
                                    bool_t add_glyph_cache) {
  font_ft_t* font = (font_ft_t*)f;
  ft_fontinfo* sf = &(font->ft_font);
  FT_Glyph glyph;
  FT_GlyphSlot glyf;
  uint32_t flags = FT_LOAD_DEFAULT | FT_LOAD_RENDER | FT_LOAD_NO_AUTOHINT;

  if (font->mono) {
    flags |= FT_LOAD_TARGET_MONO;
  }

  FT_Set_Char_Size(sf->face, 0, font_ft_get_char_size(sf->face, font_size), 0, 72);
  if (!FT_Load_Char(sf->face, c, flags)) {
    glyf = sf->face->glyph;
    FT_Get_Glyph(glyf, &glyph);

    g->format = GLYPH_FMT_ALPHA;
    g->h = glyf->bitmap.rows;
    g->w = glyf->bitmap.width;
    g->pitch = glyf->bitmap.pitch;
    g->x = glyf->bitmap_left;
    g->y = -glyf->bitmap_top;
    g->data = glyf->bitmap.buffer;
    g->advance = glyf->metrics.horiAdvance / 64;
    g->chr = (uint16_t)c;
    g->bidi_type = FONT_BIDI_TYPE_LTR;
    g->glyph_index = FT_Get_Char_Index(sf->face, c);

    if (g->data != NULL) {
      if (glyf->bitmap.pixel_mode == FT_PIXEL_MODE_MONO) {
        g->format = GLYPH_FMT_MONO;
      }

      if (add_glyph_cache) {
        glyph_ft_t* g_ft = glyph_ft_create();
        if (g_ft != NULL) {
          g_ft->glyph = *g;
          g_ft->handle = glyph;
          if (glyph_cache_add(font->cache, c, font_size, (glyph_t*)(g_ft)) != RET_OK) {
            TKMEM_FREE(g_ft);
            g_ft = NULL;
          }
        }

        if (g_ft == NULL) {
          FT_Done_Glyph(glyph);
          log_warn("out of memory\n");
          g->data = NULL;
        }
      } else {
        ret_t copy_ret = font_ft_copy_glyph_data(&glyf->bitmap, g);
        FT_Done_Glyph(glyph);
        if (copy_ret != RET_OK) {
          g->data = NULL;
        }
      }
    } else {
      FT_Done_Glyph(glyph);
    }
  }

  return g->data != NULL ? RET_OK : RET_NOT_FOUND;
}

static ret_t font_ft_get_glyph(font_t* f, wchar_t c, font_size_t font_size, glyph_t* g) {
  font_ft_t* font = (font_ft_t*)f;
  if (glyph_cache_lookup(font->cache, c, font_size, g) == RET_OK) {
    return RET_OK;
  }
  return font_ft_get_glyph_impl(f, c, font_size, g, TRUE);
}

static ret_t font_ft_init_glyphs(font_t* f, glyphs_t* glyphs, const wchar_t* str, uint32_t len,
                                 font_size_t font_size, font_raster_params_t* params) {
  bidi_t b;
  ret_t ret = RET_FAIL;
  uint32_t i = 0;
  uint32_t visual_index = 0;
  uint32_t logical_index = 0;
  uint32_t code_unit_count = 0;
  uint32_t glyph_index = 0;
  font_ft_t* font = (font_ft_t*)f;
  font_vmetrics_t vmetrics = font_get_vmetrics(f, font_size);
  bidi_init(&b, FALSE, TRUE, params->bidi_type);
  if (bidi_log2vis(&b, str, len) == RET_OK) {
    ret = glyphs_init(glyphs, b.vis_str, b.vis_str_size, len, TRUE, font_size, &vmetrics);
    goto_error_if_fail(ret == RET_OK);
    glyphs->font = f;
    glyphs->destroy_glyph = font_ft_destroy_glyph_data;
    ret = RET_FAIL;

    for (visual_index = 0; visual_index < b.vis_str_size;
         visual_index += code_unit_count, glyph_index++) {
      glyph_t* g = NULL;
      logical_index =
          b.positions_V_to_L != NULL ? (uint32_t)b.positions_V_to_L[visual_index] : visual_index;
      uint32_t c = font_loader_get_codepoint(str, len, &logical_index, &code_unit_count);
      goto_error_if_fail(logical_index < len && code_unit_count > 0 &&
                         visual_index + code_unit_count <= b.vis_str_size &&
                         glyph_index < glyphs->length);

      for (i = 0; i < code_unit_count; i++) {
        glyphs->l2v_maps[logical_index + i] = (int32_t)glyph_index;
      }
      glyphs->v2l_maps[glyph_index] = (int32_t)logical_index;

      g = &glyphs->glyphs[glyph_index];
      if (font_ft_get_glyph_impl(f, c, font_size, g, FALSE) != RET_OK) {
        g->w = 0;
        g->h = 0;
      }
      // chr只有16位，非BMP字符保存高代理，避免光标映射取到低代理。
      g->chr = (uint16_t)str[logical_index];
      g->str_count = code_unit_count;
      g->glyph_count = 1;
    }
    glyphs->length = glyph_index;
    ret = RET_OK;
  }
error:
  bidi_deinit(&b);
  if (ret != RET_OK) {
    glyphs_deinit(glyphs);
  }
  return ret;
}

static font_vmetrics_t font_ft_get_vmetrics(font_t* f, font_size_t font_size) {
  int32_t height = 0;
  font_vmetrics_t vmetrics;
  font_ft_t* font = (font_ft_t*)f;
  ft_fontinfo* sf = &(font->ft_font);

  FT_Set_Char_Size(sf->face, 0, font_ft_get_char_size(sf->face, font_size), 0, 72);

  height = FT_MulFix(sf->face->height, sf->face->size->metrics.y_scale);
  vmetrics.ascent = FT_MulFix(sf->face->ascender, sf->face->size->metrics.y_scale);
  vmetrics.descent = FT_MulFix(sf->face->descender, sf->face->size->metrics.y_scale);
  vmetrics.line_gap = height - (vmetrics.ascent - vmetrics.descent);

  vmetrics.font_ascender = sf->face->ascender;
  vmetrics.font_descender = sf->face->descender;
  vmetrics.units_per_em = sf->face->units_per_EM;

  vmetrics.ascent = vmetrics.ascent >> 6;
  vmetrics.descent = vmetrics.descent >> 6;
  vmetrics.line_gap = vmetrics.line_gap >> 6;

  return vmetrics;
}

static ret_t font_ft_shrink_cache(font_t* f, uint32_t cache_nr) {
  font_ft_t* font = (font_ft_t*)f;

  return glyph_cache_shrink(font->cache, cache_nr);
}

static ret_t font_ft_destroy(font_t* f) {
  font_ft_t* font = (font_ft_t*)f;
  glyph_cache_destroy(font->cache);

  FT_Done_FreeType(font->ft_font.library);

  TKMEM_FREE(f);

  return RET_OK;
}

static ret_t destroy_glyph(void* data) {
  return glyph_ft_destory((glyph_ft_t*)(data));
}

static ret_t font_ft_destroy_glyph_data(void* data) {
  glyph_t* g = (glyph_t*)data;
  if (g != NULL) {
    TKMEM_FREE(g->data);
    memset(g, 0x00, sizeof(glyph_t));
  }

  return RET_OK;
}

static font_t* font_ft_create_ex(const char* name, const uint8_t* buff, uint32_t size,
                                 bool_t mono) {
  font_ft_t* f = NULL;
  return_value_if_fail(buff != NULL && name != NULL, NULL);

  f = TKMEM_ZALLOC(font_ft_t);
  return_value_if_fail(f != NULL, NULL);

  f->mono = mono;
  if (FT_Init_FreeType(&f->ft_font.library)) {
    TKMEM_FREE(f);
    return NULL;
  }

  if (FT_New_Memory_Face(f->ft_font.library, buff, size, 0, &f->ft_font.face)) {
    FT_Done_FreeType(f->ft_font.library);
    TKMEM_FREE(f);
    return NULL;
  }

  if (FT_Select_Charmap(f->ft_font.face, FT_ENCODING_UNICODE)) {
    FT_Select_Charmap(f->ft_font.face, FT_ENCODING_ADOBE_LATIN_1);
  }

  f->base.match = font_ft_match;
  f->base.destroy = font_ft_destroy;
  f->base.get_glyph = font_ft_get_glyph;
  f->base.init_glyphs = font_ft_init_glyphs;
  f->base.get_vmetrics = font_ft_get_vmetrics;
  f->base.shrink_cache = font_ft_shrink_cache;
  f->base.desc = mono ? "mono(freetype)" : "truetype(freetype)";

  tk_strncpy(f->base.name, name, MAX_PATH);

  f->cache = glyph_cache_create(TK_GLYPH_CACHE_NR, destroy_glyph);
  if (f->cache == NULL) {
    FT_Done_FreeType(f->ft_font.library);
    TKMEM_FREE(f);
    return NULL;
  }

  return &(f->base);
}

font_t* font_ft_mono_create(const char* name, const uint8_t* buff, uint32_t size) {
  return font_ft_create_ex(name, buff, size, TRUE);
}

font_t* font_ft_create(const char* name, const uint8_t* buff, uint32_t size) {
#ifdef WITH_LCD_MONO
  return font_ft_create_ex(name, buff, size, TRUE);
#else
  return font_ft_create_ex(name, buff, size, FALSE);
#endif
}

static font_t* font_ft_load(font_loader_t* loader, const char* name, const uint8_t* buff,
                            uint32_t buff_size) {
  (void)loader;

  return font_ft_create(name, buff, buff_size);
}

font_loader_t* font_loader_ft(void) {
  static font_loader_t loader;
  loader.type = ASSET_TYPE_FONT_TTF;
  loader.load = font_ft_load;

  return &loader;
}

static font_t* font_ft_load_mono(font_loader_t* loader, const char* name, const uint8_t* buff,
                                 uint32_t buff_size) {
  (void)loader;

  return font_ft_create_ex(name, buff, buff_size, TRUE);
}

font_loader_t* font_loader_ft_mono(void) {
  static font_loader_t loader;
  loader.type = ASSET_TYPE_FONT_TTF;
  loader.load = font_ft_load_mono;

  return &loader;
}
#else
font_loader_t* font_loader_ft(void) {
  return NULL;
}

font_t* font_ft_mono_create(const char* name, const uint8_t* buff, uint32_t size) {
  return NULL;
}

font_t* font_ft_create(const char* name, const uint8_t* buff, uint32_t size) {
  return NULL;
}
#endif /*WITH_FT_FONT*/
