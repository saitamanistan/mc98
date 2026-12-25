# SPEC / TEST: Menu Bar and Key Bindings (Issue #5)

## Specification
- `F9` opens the bordered dropdown menu (`Left`, `File`, `Command`, `Options`, `Right`) directly beneath row `0` with yellow-reverse active title and selected item.
- `Left`/`Right` switches group, `Up`/`Down` selects item, `Enter` executes, `ESC` cancels.
- Function keys: `F3` Viewer, `F4` Editor, `G` Path, `U`/`Backspace` Parent directory.

## Results
- C89 unit test (`tests/test_menu.c`): passed.
- FreeDOS + Unicorn (`tests/run_freedos_menu.py`): passed prior to dropdown border update.
- Unverified: MS-DOS 6.20 and real hardware visual check of the bordered dropdown.
