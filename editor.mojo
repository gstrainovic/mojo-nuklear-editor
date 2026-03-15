"""
editor.mojo — Nuklear Mojo Code Editor
Minimaler Text-Editor: Toolbar (Öffnen/Speichern) + NK_EDIT_BOX.
Zoom: Ctrl+Plus / Ctrl+Minus / Ctrl+0
Font: JetBrains Mono Nerd Font
"""

from nk import (
    NuklearApp,
    NK_WINDOW_BORDER,
    NK_WINDOW_TITLE,
    NK_TEXT_LEFT,
    NK_EDIT_BOX,
)
from memory import UnsafePointer, memset
from memory.unsafe_pointer import alloc

comptime FONT_PATH = "/home/g/.local/share/fonts/JetBrainsMonoNerdFont-Regular.ttf"
comptime LIB_PATH = "./bridge/libnk_bridge.so"
comptime BUF_SIZE = 65536


fn read_file(path: String) raises -> String:
    with open(path, "r") as f:
        return f.read()


fn write_file(path: String, content: String) raises:
    with open(path, "w") as f:
        _ = f.write(content)


fn buf_to_string(buf: UnsafePointer[Int8, _], length: Int32) -> String:
    """Konvertiert raw Int8-Buffer in Mojo String."""
    var result = String()
    for i in range(Int(length)):
        result += chr(Int(buf[i]))
    return result


fn main() raises:
    var app = NuklearApp(
        LIB_PATH,
        "Nuklear Mojo Editor",
        900,
        650,
        font_path=FONT_PATH,
        font_size=16.0,
    )

    # Text-Buffer (heap, persistent über Frames)
    var buf = alloc[Int8](BUF_SIZE + 1)
    memset(buf, 0, BUF_SIZE + 1)
    var buf_len: Int32 = 0

    var filename = String("")
    var status_msg = String(
        "Ctrl++ Zoom rein  |  Ctrl+- Zoom raus  |  Ctrl+0 Reset"
    )

    var flags = Int32(NK_WINDOW_BORDER | NK_WINDOW_TITLE)

    while app.poll_events():
        var win_title = "Editor" if len(filename) == 0 else filename

        if app.begin(win_title, 0, 0, 900, 650, flags):
            # ── Toolbar ───────────────────────────────────────────────────
            app.layout_row_static(32, 110, 3)

            if app.button_label("Öffnen"):
                var path = "/tmp/test_edit.txt"
                try:
                    var content = read_file(path)
                    var bytes = content.as_bytes()
                    var n = min(len(bytes), BUF_SIZE)
                    for i in range(n):
                        buf[i] = Int8(bytes[i])
                    buf[n] = 0
                    buf_len = Int32(n)
                    filename = path
                    status_msg = "Geöffnet: " + path
                except:
                    status_msg = "Fehler beim Öffnen"

            if app.button_label("Speichern"):
                var path = (
                    filename if len(filename) > 0 else "/tmp/test_edit.txt"
                )
                var content = buf_to_string(buf, buf_len)
                try:
                    write_file(path, content)
                    filename = path
                    status_msg = "Gespeichert: " + path
                except:
                    status_msg = "Fehler beim Speichern"

            var font_sz = app.get_font_size()
            app.label("Zoom: " + String(Int(font_sz)) + "px", NK_TEXT_LEFT)

            # ── Statuszeile ───────────────────────────────────────────────
            app.layout_row_dynamic(22, 1)
            app.label(status_msg, NK_TEXT_LEFT)

            # ── Editor-Bereich ────────────────────────────────────────────
            app.layout_row_dynamic(545, 1)
            _ = app.edit_string(Int32(NK_EDIT_BOX), buf, buf_len, BUF_SIZE)

        app.end()
        app.render(0.12, 0.12, 0.14)

    buf.free()
    app.shutdown()
