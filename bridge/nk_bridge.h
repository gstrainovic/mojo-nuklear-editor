#ifndef NK_BRIDGE_H
#define NK_BRIDGE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Lifecycle */
/* font_path: Pfad zur TTF-Datei, NULL = Default-Font */
void* nkb_init(const char* title, int width, int height,
               const char* font_path, float font_size);
int   nkb_poll_events(void* ctx);
void  nkb_render(void* ctx, float r, float g, float b, float a);
void  nkb_shutdown(void* ctx);

/* Window */
int  nkb_begin(void* ctx, const char* title, float x, float y, float w, float h, int flags);
void nkb_end(void* ctx);

/* Layout */
void nkb_layout_row_dynamic(void* ctx, float height, int cols);
void nkb_layout_row_static(void* ctx, float height, int item_width, int cols);

/* Widgets */
int  nkb_button_label(void* ctx, const char* label);
void nkb_label(void* ctx, const char* text, int align);
int  nkb_slider_float(void* ctx, float min, float* val, float max, float step);
int  nkb_slider_int(void* ctx, int min, int* val, int max, int step);
int  nkb_property_int(void* ctx, const char* name, int min, int* val, int max, int step, float ipx);
int  nkb_checkbox_label(void* ctx, const char* label, int* active);
int  nkb_option_label(void* ctx, const char* label, int active);

/* Color combo (vereinfacht) */
int  nkb_combo_begin_color(void* ctx, unsigned char r, unsigned char g, unsigned char b, unsigned char a, float popup_w, float popup_h);
void nkb_combo_end(void* ctx);

/* Zoom */
float nkb_get_font_size(void* ctx);

/* Text-Edit */
/* flags: NKB_EDIT_FIELD (single-line) oder NKB_EDIT_BOX (multi-line) */
int  nkb_edit_string(void* ctx, int flags, char* buffer, int* len, int max_len);

/* Window flags (Konstanten für Mojo) */
#define NKB_WINDOW_BORDER       (1 << 0)
#define NKB_WINDOW_MOVABLE      (1 << 1)
#define NKB_WINDOW_SCALABLE     (1 << 2)
#define NKB_WINDOW_CLOSABLE     (1 << 3)
#define NKB_WINDOW_MINIMIZABLE  (1 << 4)
#define NKB_WINDOW_TITLE        (1 << 6)

/* Text alignment */
#define NKB_TEXT_LEFT    0x11
#define NKB_TEXT_CENTER  0x12
#define NKB_TEXT_RIGHT   0x14

/* Edit flags */
#define NKB_EDIT_FIELD     (NK_EDIT_FIELD)
#define NKB_EDIT_BOX       (NK_EDIT_BOX)
#define NKB_EDIT_CLIPBOARD (NK_EDIT_SELECTABLE|NK_EDIT_CLIPBOARD)

#ifdef __cplusplus
}
#endif

#endif /* NK_BRIDGE_H */
