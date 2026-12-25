# SPEC: 一覧件数と Shift-JIS ファイル名表示（Issue #7）

- 1 パネルの表示上限を 300 項目とし、非ルートの `..` も 1 項目に数える。上限を超えたら従来同様、一覧が不完全であることを両画面に警告する。検出済みの項目のみ表示・操作する。
- 一覧と状態表示の文字出力で有効な Shift-JIS 2 バイト文字を PC-98 文字 VRAM の左右セルに変換する。半角文字は 1 セル、全角文字は 2 セルとし、領域末尾で全角文字を分割しない。不正な先行バイト・末尾バイトは `?` として表示する。
- DOS から取得した 8.3 ファイル名の元バイト列は変換せずに操作する。日本語名の手入力、長いファイル名、照合順の日本語対応は対象外。対象 DOS のファイル名サポートに依存する。
- 複数選択（PR #21）が統合された後は、省略中の一括操作を拒否する既存方針を維持する。

# TEST

- 単体: Shift-JIS の英数字・半角・全角、先行・後続バイトの境界、禁則 0x7f、不正な組合せと表示境界。
- DOS: 300 件以下と 301 件以上の一覧、上限警告、非ルートの `..`、Shift-JIS 名の VRAM セルとファイル操作を FreeDOS の一時ディスクで確認する。
- Open Watcom small model でリンクできることを確認。MS-DOS や入力・長いファイル名は別途検証する。

実行結果: C89 単体テストと Open Watcom ビルド成功。FreeDOS + Unicorn で親項目を含む 300 件と 301 件超の警告、Shift-JIS 名の VRAM セルとファイルオープン、2 バイト目が `0x5c` のディレクトリへの移動・子ファイル表示・親への復帰を確認。既存のコピー・移動・削除・名前変更も回帰成功。MS-DOS、他の日本語文字・書き込み操作、日本語名の入力は未検証。

DOS テストには `as` / `ld`、名前付きキー `press()` を備えた pc98-clean-bios の拡張 API が必要。現行固定サブモジュールには未収録。

```sh
cc -std=c89 -Wall -Wextra -Werror -pedantic tests/test_text_cells.c -o /tmp/test-text-cells
/tmp/test-text-cells
/path/to/python tests/run_freedos_directory_list.py --clean-bios /path/to/pc98-clean-bios \
  --banks /path/to/banks --image /path/to/freedos98-min.img --exe MC98.EXE
```
