/* nk_bridge.c — Nuklear + SDL3 Bridge Library für Mojo FFI
 *
 * Kompiliert Nuklear + SDL3-Renderer zu libnk_bridge.so.
 * Alle SDL- und Nuklear-Komplexität bleibt in C.
 * Mojo ruft nur die nkb_*-Funktionen auf.
 */

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

/* ── Nuklear Konfiguration ─────────────────────────────────────────────── */
#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_INCLUDE_COMMAND_USERDATA
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
/* SDL-Symbole statt libc direkt nutzen */
#define NK_ASSERT(c)         SDL_assert(c)
#define NK_STATIC_ASSERT(e)  SDL_COMPILE_TIME_ASSERT(,e)
#define NK_MEMSET(d,c,l)     SDL_memset(d,c,l)
#define NK_MEMCPY(d,s,l)     SDL_memcpy(d,s,l)
#define NK_VSNPRINTF(s,n,f,a) SDL_vsnprintf(s,n,f,a)
#define NK_STRTOD(s,e)       SDL_strtod(s,e)
/* NK_DTOA-Emulation über snprintf */
static char* _nkb_dtoa(char *s, double d) {
    SDL_snprintf(s, 99999, "%.17g", d); return s;
}
#define NK_DTOA(s,d)         _nkb_dtoa(s,d)
#define NK_INV_SQRT(f)       (1.0f / SDL_sqrtf(f))
#define NK_SIN(f)            SDL_sinf(f)
#define NK_COS(f)            SDL_cosf(f)
/* stb_truetype via SDL */
#define STBTT_ifloor(x)   ((int)SDL_floor(x))
#define STBTT_iceil(x)    ((int)SDL_ceil(x))
#define STBTT_sqrt(x)     SDL_sqrt(x)
#define STBTT_pow(x,y)    SDL_pow(x,y)
#define STBTT_fmod(x,y)   SDL_fmod(x,y)
#define STBTT_cos(x)      SDL_cosf(x)
#define STBTT_acos(x)     SDL_acos(x)
#define STBTT_fabs(x)     SDL_fabs(x)
#define STBTT_assert(x)   SDL_assert(x)
#define STBTT_strlen(x)   SDL_strlen(x)
#define STBTT_memcpy      SDL_memcpy
#define STBTT_memset      SDL_memset
#define stbtt_uint8       Uint8
#define stbtt_int8        Sint8
#define stbtt_uint16      Uint16
#define stbtt_int16       Sint16
#define stbtt_uint32      Uint32
#define stbtt_int32       Sint32
#define STBRP_SORT        SDL_qsort
#define STBRP_ASSERT      SDL_assert
/* bool aus SDL */
#define NK_BOOL bool

#define NK_IMPLEMENTATION
#include "../nuklear.h"
#define NK_SDL3_RENDERER_IMPLEMENTATION
#include "../demo/sdl3_renderer/nuklear_sdl3_renderer.h"

#include "nk_bridge.h"

/* ── Interner App-State ─────────────────────────────────────────────────── */
typedef struct {
    SDL_Window   *window;
    SDL_Renderer *renderer;
    struct nk_context *ctx;
    float scale;
    char  font_path[512];    /* für Zoom-Reload */
    float font_size;         /* aktuelle Größe (ohne DPI-Scale) */
    float font_size_default; /* Ausgangsgröße für Ctrl+0 */
} NkbApp;

/* ── Hilfsmakro: ctx → NkbApp ──────────────────────────────────────────── */
static NkbApp* _app(void *ctx) {
    /* nk_sdl speichert NkbApp-Pointer im userdata über nk_handle */
    return (NkbApp*)nk_sdl_get_userdata((struct nk_context*)ctx).ptr;
}

/* ── Font neu backen (für Zoom) ─────────────────────────────────────────── */
static void _reload_font(void *ctx_ptr, float new_size)
{
    struct nk_context *ctx = (struct nk_context*)ctx_ptr;
    NkbApp *app = _app(ctx_ptr);
    struct nk_font_atlas *atlas;
    struct nk_font_config config;
    struct nk_font *font = NULL;
    float size;

    if (new_size < 8.0f || new_size > 72.0f) return;

    atlas  = nk_sdl_font_stash_begin(ctx);
    config = nk_font_config(0);
    size   = new_size * app->scale;

    if (app->font_path[0])
        font = nk_font_atlas_add_from_file(atlas, app->font_path, size, &config);
    if (!font)
        font = nk_font_atlas_add_default(atlas, size, &config);

    nk_sdl_font_stash_end(ctx);
    font->handle.height /= app->scale;
    nk_style_set_font(ctx, &font->handle);
    app->font_size = new_size;
}

/* ── Lifecycle ──────────────────────────────────────────────────────────── */

void* nkb_init(const char* title, int width, int height,
               const char* font_path, float font_size)
{
    NkbApp *app;
    struct nk_context *ctx;
    float scale;

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_Init: %s", SDL_GetError());
        return NULL;
    }

    app = SDL_malloc(sizeof(NkbApp));
    if (!app) return NULL;
    SDL_zerop(app);

    if (!SDL_CreateWindowAndRenderer(title, width, height,
                                     SDL_WINDOW_RESIZABLE, &app->window, &app->renderer)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "CreateWindowAndRenderer: %s", SDL_GetError());
        SDL_free(app);
        return NULL;
    }

    SDL_SetRenderVSync(app->renderer, 1);

    scale = SDL_GetWindowDisplayScale(app->window);
    SDL_SetRenderScale(app->renderer, scale, scale);
    app->scale = scale;

    ctx = nk_sdl_init(app->window, app->renderer, nk_sdl_allocator());
    app->ctx = ctx;

    /* App-Pointer via nk_sdl userdata speichern */
    nk_sdl_set_userdata(ctx, nk_handle_ptr((void*)app));

    /* Font-Pfad + Größe im App-State merken */
    if (font_path)
        SDL_strlcpy(app->font_path, font_path, sizeof(app->font_path));
    app->font_size = (font_size > 0 ? font_size : 16.0f);
    app->font_size_default = app->font_size;

    /* Font laden via _reload_font */
    _reload_font((void*)ctx, app->font_size);

    /* KEIN nk_input_begin hier — wird von nkb_poll_events übernommen */
    return (void*)ctx;
}

int nkb_poll_events(void *ctx_ptr)
{
    struct nk_context *ctx = (struct nk_context*)ctx_ptr;
    NkbApp *app = _app(ctx_ptr);
    SDL_Event evt;

    /* Korrekte Reihenfolge: begin → events sammeln → end
     * Dann baut der User seine UI, danach render() */
    nk_input_begin(ctx);

    while (SDL_PollEvent(&evt)) {
        if (evt.type == SDL_EVENT_QUIT) {
            nk_input_end(ctx);
            return 0;
        }
        /* Ctrl+Plus / Ctrl+Minus / Ctrl+0 → Zoom */
        if (evt.type == SDL_EVENT_KEY_DOWN) {
            SDL_Keymod mod = SDL_GetModState();
            if (mod & SDL_KMOD_CTRL) {
                SDL_Keycode k = evt.key.key;
                if (k == SDLK_EQUALS || k == SDLK_PLUS || k == SDLK_KP_PLUS)
                    _reload_font(ctx_ptr, app->font_size + 2.0f);
                else if (k == SDLK_MINUS || k == SDLK_KP_MINUS)
                    _reload_font(ctx_ptr, app->font_size - 2.0f);
                else if (k == SDLK_0 || k == SDLK_KP_0)
                    _reload_font(ctx_ptr, app->font_size_default);
            }
        }
        SDL_ConvertEventToRenderCoordinates(app->renderer, &evt);
        nk_sdl_handle_event(ctx, &evt);
    }

    nk_input_end(ctx);
    return 1;
}

void nkb_render(void *ctx_ptr, float r, float g, float b, float a)
{
    struct nk_context *ctx = (struct nk_context*)ctx_ptr;
    NkbApp *app = _app(ctx_ptr);

    /* Nur rendern — Input-Verwaltung liegt in poll_events */
    SDL_SetRenderDrawColorFloat(app->renderer, r, g, b, a);
    SDL_RenderClear(app->renderer);
    nk_sdl_render(ctx, NK_ANTI_ALIASING_ON);
    nk_sdl_update_TextInput(ctx);
    SDL_RenderPresent(app->renderer);
}

void nkb_shutdown(void *ctx_ptr)
{
    struct nk_context *ctx = (struct nk_context*)ctx_ptr;
    NkbApp *app = _app(ctx_ptr);

    nk_sdl_shutdown(ctx);
    SDL_DestroyRenderer(app->renderer);
    SDL_DestroyWindow(app->window);
    SDL_free(app);
    SDL_Quit();
}

/* ── Window ─────────────────────────────────────────────────────────────── */

int nkb_begin(void *ctx, const char *title,
              float x, float y, float w, float h, int flags)
{
    return nk_begin((struct nk_context*)ctx, title,
                    nk_rect(x, y, w, h), (nk_flags)flags);
}

void nkb_end(void *ctx)
{
    nk_end((struct nk_context*)ctx);
}

/* ── Layout ─────────────────────────────────────────────────────────────── */

void nkb_layout_row_dynamic(void *ctx, float height, int cols)
{
    nk_layout_row_dynamic((struct nk_context*)ctx, height, cols);
}

void nkb_layout_row_static(void *ctx, float height, int item_width, int cols)
{
    nk_layout_row_static((struct nk_context*)ctx, height, item_width, cols);
}

/* ── Widgets ─────────────────────────────────────────────────────────────── */

int nkb_button_label(void *ctx, const char *label)
{
    return nk_button_label((struct nk_context*)ctx, label);
}

void nkb_label(void *ctx, const char *text, int align)
{
    nk_label((struct nk_context*)ctx, text, (nk_flags)align);
}

int nkb_slider_float(void *ctx, float min, float *val, float max, float step)
{
    return nk_slider_float((struct nk_context*)ctx, min, val, max, step);
}

int nkb_slider_int(void *ctx, int min, int *val, int max, int step)
{
    return nk_slider_int((struct nk_context*)ctx, min, val, max, step);
}

int nkb_property_int(void *ctx, const char *name,
                     int min, int *val, int max, int step, float ipx)
{
    return nk_property_int((struct nk_context*)ctx, name, min, val, max, step, ipx);
}

int nkb_checkbox_label(void *ctx, const char *label, int *active)
{
    return nk_checkbox_label((struct nk_context*)ctx, label, (nk_bool*)active);
}

int nkb_option_label(void *ctx, const char *label, int active)
{
    return nk_option_label((struct nk_context*)ctx, label, (nk_bool)active);
}

int nkb_combo_begin_color(void *ctx,
                          unsigned char r, unsigned char g,
                          unsigned char b, unsigned char a,
                          float popup_w, float popup_h)
{
    struct nk_color col = {r, g, b, a};
    return nk_combo_begin_color((struct nk_context*)ctx, col,
                                nk_vec2(popup_w, popup_h));
}

void nkb_combo_end(void *ctx)
{
    nk_combo_end((struct nk_context*)ctx);
}

/* ── Zoom ────────────────────────────────────────────────────────────────── */

float nkb_get_font_size(void *ctx_ptr)
{
    return _app(ctx_ptr)->font_size;
}

/* ── Text-Edit ───────────────────────────────────────────────────────────── */

int nkb_edit_string(void *ctx, int flags, char *buf, int *len, int max_len)
{
    return nk_edit_string((struct nk_context*)ctx,
                          (nk_flags)flags, buf, len, max_len, nk_filter_default);
}
