# SPEC / TEST: ビューアのスクロール・検索（Issue #9）

- ファイルは編集せず表示する。行は 78 セルで折り返し、ASCII 検索は大文字小文字を区別せず前方へ検索する。N は次の一致、未一致時は通知する。Q/Esc は一覧に戻る。
- 空ファイル、長い行、Shift-JIS、ページ移動、65 ページを超える前後移動、複数一致・未一致を確認する。日本語文字列の検索は対象外。
- C89 単体テストは実装本体の行描画・折返し・前方検索を使い、境界・空入力・大小文字・末尾を検証する。FreeDOS の一時ディスクでは実 UI を操作する。MS-DOS は別途検証する。

実行結果: C89 単体テスト、Open Watcom ビルド、FreeDOS + Unicorn で空ファイル、78 セル折返し、Shift-JIS、上下スクロール、大文字小文字を区別しない複数一致・未一致、65 ページ先からの戻り、内容保持を確認。MS-DOS・実機・日本語検索は未検証。

DOS テストには pc98-clean-bios の `press()` / `snapshot()` / `restore()` / `read_file()` を含む拡張 API が必要。現行固定サブモジュールには未収録。

```sh
cc -std=c89 -Wall -Wextra -Werror -pedantic tests/test_viewer.c -o /tmp/test-viewer
/tmp/test-viewer
/path/to/python tests/run_freedos_viewer.py --clean-bios /path/to/pc98-clean-bios \
  --banks /path/to/banks --image /path/to/freedos98-min.img --exe MC98.EXE
```
