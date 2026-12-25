# SPEC / TEST: Display Modes and Input (Issue #11)

## Specification
- Independent left/right pane paths, dual/single pane toggle, `Tab` switching, color scheme toggle (`T`), `Shift+F1`/`F2` top/end navigation, and destination edit/cancel.

## Test Cases
- Normal: dual/single toggle retains pane paths; `T` changes TVRAM attribute byte; destination defaults to opposite pane path.
- Error: `ESC` and `N` leave source and destination directories untouched.

## Results
- Python unit tests (`tests/test_display_helpers.py`): passed.
- FreeDOS + Unicorn (`tests/run_freedos_display.py`): passed prior to menu refactor.
- Unverified: updating `run_freedos_display.py` for the F9 dropdown menu, MS-DOS 6.20, monochrome display, and real hardware.
