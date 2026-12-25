# SPEC / TEST: ビューアのスクロール・検索（Issue #9）

- ファイルは編集せず表示する。行は 78 セルで折り返し、ASCII 検索は大文字小文字を区別せず前方へ検索する。N は次の一致、P は前の一致、未一致時は通知する。Q/Esc は一覧に戻る。
- 検索一致箇所（`[found, found + strlen(query))`）はビューア上で黄色反転（`0xC5`）で強調表示する。一致解除（スクロール・次検索未一致・空検索）時は通常属性（`0xE1`）へ戻す。
- スクロール時のちらつきを抑えるため、描画前に全 25 行を消去しない。
  - 各行描画（`viewer_row`）は末尾から 80 桁目までを空白・既定属性（`0xE1`）で上書きし、前フレームの残像を消す。
  - 1 行スクロール（`UP`/`DOWN`）は GDC 帰線期間（ポート `0x60` の bit 5、タイムアウト上限あり）を待ってからテキスト VRAM の本文行（1〜21 行）を 1 行ぶんシフトし、新規に現れた 1 行（下スクロール時は 21 行目、上スクロール時は 1 行目）のみファイルから再描画する。
  - ページ移動は `SPACE`/Enter/`PageDown`（PC-98 `ROLL UP`, scan `0x36`）と `B`/`PageUp`（PC-98 `ROLL DOWN`, scan `0x37`）に対応する。
  - バックスクロールの高速化のため、直近の表示行オフセット履歴（リング／スタック最大 256 行）を保持し、履歴内なら先頭からの再走査なしで即座に戻る。履歴外のみバッファ読み込み付き `viewer_previous()` で再計算する。
  - ヘッダ（0 行目）・操作ガイド（23 行目）・ファンクションバー（24 行目）は初回のみ描画し、ステータス行（22 行目）は内容変化時のみ更新する。
- 空ファイル、長い行、Shift-JIS、ページ移動、65 ページを超える前後移動、複数一致・未一致、1 行上下スクロールの残像なし・本文シフトを確認する。日本語文字列の検索、GDC ハードウェア分割領域スクロール（`SCROLL`/`SAD`）は今回未対応。
- C89 単体テストは実装本体の行描画・折返し・末尾クリア・本文行シフト・前方検索を検証する。FreeDOS の一時ディスクでは実 UI を操作する。MS-DOS は別途検証する。

実行結果:
- 以前: C89 単体テスト、Open Watcom ビルド、FreeDOS + Unicorn で空ファイル、78 セル折返し、Shift-JIS、上下スクロール、大文字小文字を区別しない複数一致・未一致、65 ページ先からの戻り、内容保持を確認。
- 2026-12-25 10:53 JST: ちらつき対策（全画面消去の廃止、行末クリア、GDC VSYNC 待ち + 1 行差分シフト）を実装。C89 単体テスト（`-Wall -Wextra -Werror -pedantic`）で末尾クリア・`viewer_shift_rows(±1)`・`viewer_clear_row` を含む全検証合格。Open Watcom（`binl64/wcl`）で `MC98.EXE`（36,398 bytes）ビルド成功。
- 2026-12-25 11:02 JST: バックスクロール高速化（256 行リング履歴キャッシュ `ViewerHist` + 512B バッファ付き `viewer_previous()`）と PC-98 `PageDown`/`PageUp`（`ROLL UP` `0x36` / `ROLL DOWN` `0x37`）対応を実装。C89 単体テスト合格、Open Watcom で `MC98.EXE`（38,118 bytes）および起動可能 `mc98-test.fdi` を再生成・検証済み。
- 2026-12-25 11:07 JST: 検索一致箇所の黄色反転（`0xC5`）強調表示（`viewer_row_hl()`）と `P` キーによる前の一致移動（`viewer_search_prev()`）を追加。C89 単体テスト合格、Open Watcom で `MC98.EXE`（38,878 bytes）および起動可能 `mc98-test.fdi` を再生成・検証済み。
- 未実施: 差分スクロール版の FreeDOS / MS-DOS / pc98-gui / 実機での体感・残像・VSYNC 待ち・PageUp/PageDown 確認。日本語検索と GDC 分割領域スクロール（`SCROLL`/`SAD`）は未対応。

DOS テストには pc98-clean-bios の `press()` / `snapshot()` / `restore()` / `read_file()` を含む拡張 API が必要。現行固定サブモジュールには未収録。

```sh
cc -std=c89 -Wall -Wextra -Werror -pedantic tests/test_viewer.c -o /tmp/test-viewer
/tmp/test-viewer
/path/to/python tests/run_freedos_viewer.py --clean-bios /path/to/pc98-clean-bios \
  --banks /path/to/banks --image /path/to/freedos98-min.img --exe MC98.EXE
```
