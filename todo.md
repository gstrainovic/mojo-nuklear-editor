# Nuklear-Mojo Code Editor

Ziel: Minimaler Code-Editor in Mojo mit Nuklear GUI.
Font: JetBrains Mono Nerd Font (`~/.local/share/fonts/JetBrainsMonoNerdFont-Regular.ttf`)

## Status

- [x] C-Bridge (`libnk_bridge.so`) — kompiliert, Smoke-Test OK
- [x] Mojo FFI-Bindings (`nk.mojo`) — OwnedDLHandle.call[], alle Basis-Widgets
- [x] PoC Demo (`main.mojo`) — Button, Label, Slider, Checkbox, Radio

## Architektur

```
┌─────────────────┐    FFI (OwnedDLHandle.call[])    ┌──────────────────┐
│  editor.mojo    │ ──────────────────────────────── │ libnk_bridge.so  │
│  nk.mojo        │                                  │ nuklear + SDL3   │
└─────────────────┘                                  └──────────────────┘
```

---

## Phase 1: Font-Loading in Bridge

### 1.1 `nkb_init` erweitern: TTF-Font laden

- [ ] `nkb_init` nimmt neuen Parameter `const char* font_path` und `float font_size`
- [ ] Font laden via `nk_font_atlas_add_from_file()` statt Default-Font
- [ ] Fallback auf Default-Font wenn `font_path == NULL`
- [ ] Neue Signatur in `nk_bridge.h`:
  ```c
  void* nkb_init(const char* title, int width, int height,
                 const char* font_path, float font_size);
  ```
- [ ] `nk.mojo` und `main.mojo` auf neue Signatur anpassen
- [ ] Testen: JetBrains Mono erscheint im Fenster

---

## Phase 2: Edit-Widget in Bridge

### 2.1 `nkb_edit_string` hinzufügen

- [ ] `nk_bridge.h` erweitern:
  ```c
  // flags: NK_EDIT_BOX (multi-line) oder NK_EDIT_FIELD (single-line)
  // Gibt nk_flags zurück (NK_EDIT_COMMITED etc.)
  int nkb_edit_string(void* ctx, int flags, char* buffer, int* len, int max_len);
  ```
- [ ] `nk_bridge.c` implementieren:
  ```c
  int nkb_edit_string(void *ctx, int flags, char *buf, int *len, int max_len) {
      return nk_edit_string((struct nk_context*)ctx,
                            flags, buf, len, max_len, nk_filter_default);
  }
  ```
- [ ] Edit-Flags als Konstanten in `nk_bridge.h`:
  ```c
  #define NKB_EDIT_DEFAULT   0
  #define NKB_EDIT_FIELD     NK_EDIT_FIELD      // single-line
  #define NKB_EDIT_BOX       NK_EDIT_BOX        // multi-line
  #define NKB_EDIT_CLIPBOARD (NK_EDIT_SELECTABLE|NK_EDIT_CLIPBOARD)
  ```
- [ ] `nk.mojo`: `edit_string()` Methode hinzufügen
- [ ] Bridge neu kompilieren: `cd bridge && make`

---

## Phase 3: Editor UI (`mojo/editor.mojo`)

### 3.1 Grundstruktur

- [ ] Neues `editor.mojo` — ersetzt `main.mojo` als Einstiegspunkt
- [ ] Text-Buffer: `var content = String(capacity=65536)`
- [ ] Editor-Fenster: fullscreen (Fenster-Größe = App-Größe, keine Titelleiste)
- [ ] Layout:
  ```
  ┌─────────────────────────────────────┐
  │ [Öffnen] [Speichern]  dateiname.txt │  ← Toolbar (35px)
  ├─────────────────────────────────────┤
  │                                     │
  │   NK_EDIT_BOX (multi-line)          │  ← Editor-Area (Rest)
  │   JetBrains Mono, 14pt              │
  │                                     │
  └─────────────────────────────────────┘
  ```

### 3.2 Datei-Operationen (via Mojo stdlib)

- [ ] `open_file(path: String) -> String` — liest Datei in Buffer
- [ ] `save_file(path: String, content: String)` — schreibt Buffer in Datei
- [ ] Toolbar-Buttons rufen open/save auf
- [ ] Aktueller Dateiname in Toolbar anzeigen

### 3.3 Testen

- [ ] Editor öffnet sich mit leerem Buffer
- [ ] Text tippen funktioniert (inkl. Umlaute)
- [ ] Datei öffnen/speichern funktioniert
- [ ] Fenster skalieren → Edit-Box passt sich an

---

## Phase 4: Erweiterungen (optional, nach Phase 3)

- [ ] **Zeilennummern**: schmale linke Spalte mit `nk_label` pro Zeile
- [ ] **Statusleiste**: Zeile/Spalte unten anzeigen
- [ ] **Tabs**: mehrere Dateien via `nkb_combo` oder Button-Reihe
- [ ] **Find/Replace**: eigenes Popup-Fenster

---

## FFI-Referenz (Mojo 0.26.1)

- Alle Bridge-Aufrufe via `lib.call["name", ReturnType](args)`
- Strings: lokale `var s = str` → `s.as_c_string_slice().unsafe_ptr()`
- Value-Pointer: `UnsafePointer(to=val)`
- Opake Pointer: als `Int` (raw address)

## Font-Pfad

```
/home/g/.local/share/fonts/JetBrainsMonoNerdFont-Regular.ttf
```
