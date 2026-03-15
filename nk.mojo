"""
nk.mojo — Nuklear Mojo FFI Bindings
Wrapper um libnk_bridge.so für idiomatischen Mojo-Zugang zu Nuklear GUI.

Nutzt OwnedDLHandle.call[] statt get_function[] — umgeht Mojo 0.26.1
Limitation bei parametrisierten Typen in dynamischen Funktionssignaturen.
Opake void*-Pointer werden als Int (raw address) geführt.
"""

from sys.ffi import OwnedDLHandle
from memory import UnsafePointer

# ── Window-Flags ─────────────────────────────────────────────────────────────
comptime NK_WINDOW_BORDER      = 1 << 0
comptime NK_WINDOW_MOVABLE     = 1 << 1
comptime NK_WINDOW_SCALABLE    = 1 << 2
comptime NK_WINDOW_CLOSABLE    = 1 << 3
comptime NK_WINDOW_MINIMIZABLE = 1 << 4
comptime NK_WINDOW_TITLE       = 1 << 6

# ── Text-Alignment ────────────────────────────────────────────────────────────
comptime NK_TEXT_LEFT   = 0x11
comptime NK_TEXT_CENTER = 0x12
comptime NK_TEXT_RIGHT  = 0x14

# ── Edit-Flags (aus nuklear.h nk_edit_types) ──────────────────────────────────
# NK_EDIT_BOX = ALWAYS_INSERT(9)|SELECTABLE(5)|MULTILINE(10)|ALLOW_TAB(3)|CLIPBOARD(6)
comptime NK_EDIT_FIELD = (1 << 9) | (1 << 5) | (1 << 6)          # 608
comptime NK_EDIT_BOX   = (1 << 9) | (1 << 5) | (1 << 10) | (1 << 3) | (1 << 6)  # 1640


struct NuklearApp:
    """Nuklear GUI-App via libnk_bridge.so."""

    var _lib: OwnedDLHandle
    var _ctx: Int  # opaker void*-Pointer als raw address

    fn __init__(out self, lib_path: String, title: String,
                width: Int32, height: Int32,
                font_path: String = "", font_size: Float32 = 16.0) raises:
        self._lib = OwnedDLHandle(lib_path)
        var t = title
        var fp = font_path
        var fp_int: Int = 0
        if len(font_path) > 0:
            fp_int = Int(fp.as_c_string_slice().unsafe_ptr())
        self._ctx = self._lib.call["nkb_init", Int](
            t.as_c_string_slice().unsafe_ptr(), width, height,
            fp_int, font_size
        )
        if self._ctx == 0:
            raise Error("nkb_init fehlgeschlagen")

    fn poll_events(self) -> Bool:
        """Events verarbeiten + Zoom (Ctrl+/-/0). False = Fenster geschlossen."""
        return self._lib.call["nkb_poll_events", Int32](self._ctx) != 0

    fn render(self, r: Float32, g: Float32, b: Float32, a: Float32 = 1.0):
        """Frame rendern mit Hintergrundfarbe (RGBA 0.0-1.0)."""
        self._lib.call["nkb_render", NoneType](self._ctx, r, g, b, a)

    fn shutdown(self):
        """SDL + Nuklear freigeben."""
        self._lib.call["nkb_shutdown", NoneType](self._ctx)

    fn get_font_size(self) -> Float32:
        """Aktuelle Font-Größe abfragen (ändert sich via Ctrl+/-)."""
        return self._lib.call["nkb_get_font_size", Float32](self._ctx)

    # ── Window ────────────────────────────────────────────────────────────────

    fn begin(self, title: String, x: Float32, y: Float32,
             w: Float32, h: Float32, flags: Int32) -> Bool:
        """Fenster beginnen. Gibt True zurück wenn sichtbar/aktiv."""
        var t = title
        return self._lib.call["nkb_begin", Int32](
            self._ctx, t.as_c_string_slice().unsafe_ptr(),
            x, y, w, h, flags
        ) != 0

    fn end(self):
        """Fenster abschließen. Immer nach begin() aufrufen."""
        self._lib.call["nkb_end", NoneType](self._ctx)

    # ── Layout ────────────────────────────────────────────────────────────────

    fn layout_row_dynamic(self, height: Float32, cols: Int32):
        """Dynamisches Layout: Spalten teilen die verfügbare Breite."""
        self._lib.call["nkb_layout_row_dynamic", NoneType](
            self._ctx, height, cols
        )

    fn layout_row_static(self, height: Float32, item_width: Int32, cols: Int32):
        """Statisches Layout: Spalten mit fixer Pixelbreite."""
        self._lib.call["nkb_layout_row_static", NoneType](
            self._ctx, height, item_width, cols
        )

    # ── Widgets ───────────────────────────────────────────────────────────────

    fn button_label(self, label: String) -> Bool:
        """Button mit Text. Gibt True zurück wenn geklickt."""
        var s = label
        return self._lib.call["nkb_button_label", Int32](
            self._ctx, s.as_c_string_slice().unsafe_ptr()
        ) != 0

    fn label(self, text: String, align: Int32 = NK_TEXT_LEFT):
        """Statisches Text-Label."""
        var s = text
        self._lib.call["nkb_label", NoneType](
            self._ctx, s.as_c_string_slice().unsafe_ptr(), align
        )

    fn slider_float(self, min: Float32, mut val: Float32,
                    max: Float32, step: Float32) -> Bool:
        """Float-Slider. Gibt True zurück wenn Wert geändert."""
        return self._lib.call["nkb_slider_float", Int32](
            self._ctx, min, UnsafePointer(to=val), max, step
        ) != 0

    fn slider_int(self, min: Int32, mut val: Int32,
                  max: Int32, step: Int32) -> Bool:
        """Int-Slider. Gibt True zurück wenn Wert geändert."""
        return self._lib.call["nkb_slider_int", Int32](
            self._ctx, min, UnsafePointer(to=val), max, step
        ) != 0

    fn property_int(self, name: String, min: Int32, mut val: Int32,
                    max: Int32, step: Int32 = 1, ipx: Float32 = 1.0) -> Bool:
        """Numerisches Eingabefeld mit +/- Buttons."""
        var s = name
        return self._lib.call["nkb_property_int", Int32](
            self._ctx, s.as_c_string_slice().unsafe_ptr(), min,
            UnsafePointer(to=val), max, step, ipx
        ) != 0

    fn checkbox_label(self, label: String, mut active: Int32) -> Bool:
        """Checkbox. Gibt True zurück wenn Zustand geändert."""
        var s = label
        return self._lib.call["nkb_checkbox_label", Int32](
            self._ctx, s.as_c_string_slice().unsafe_ptr(),
            UnsafePointer(to=active)
        ) != 0

    fn option_label(self, label: String, active: Bool) -> Bool:
        """Radio-Button. Gibt True zurück wenn dieser ausgewählt."""
        var s = label
        return self._lib.call["nkb_option_label", Int32](
            self._ctx, s.as_c_string_slice().unsafe_ptr(),
            Int32(1 if active else 0)
        ) != 0

    fn edit_string(self, flags: Int32,
                   buf: UnsafePointer[Int8, _],
                   mut length: Int32,
                   max_len: Int32) -> Int32:
        """Text-Eingabefeld mit raw Buffer.
        buf: allozierter Int8-Buffer (mind. max_len+1 Bytes).
        length: aktuelle Textlänge, wird in-place aktualisiert."""
        return self._lib.call["nkb_edit_string", Int32](
            self._ctx, flags, buf, UnsafePointer(to=length), max_len
        )
