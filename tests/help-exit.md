# SPEC / TEST: Help, Exit Confirmation, Colors, and Screen Restoration (Issue #12)

## Specification
- `F1` opens help. `F10`, `Q`, or `ESC` on the main screen prompts `Exit MC98? Y/N`.
- Text VRAM, attributes, working directory, and cursor visibility are saved on startup and restored on exit.
- Cyan/blue base palette with yellow reserved for active menu header/item, marked entries, search hits, and warnings/errors/prompts.
- Text cursor is hidden during normal UI and shown only during text input, external tools, and exit.

## Results
- C89 unit test (`tests/test_screen.c`, including color helpers, `is_quit_key()`, `ui_entry_attr()`, and `cursor_offset()`): passed.
- Unverified: MS-DOS 6.20 and real PC-98 hardware.
