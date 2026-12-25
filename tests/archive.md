# SPEC / TEST: DOS 書庫ツール連携（Issue #10）

- LHA.EXE/COM または RAR.EXE/COM を検出し、対応する拡張子の単一ファイルについて一覧・展開、通常ファイルからの新規書庫作成を行う。既存書庫の上書きはしない。
- 書庫の形式判定は拡張子を ASCII 大文字小文字を区別せず判定し、それ以外は未対応とする。正常・異常・境界を実装本体の単体テストで検証する。
- FreeDOS + Unicorn の一時ディスクで、利用者が指定した実際の DOS LHA または RAR を使い、新規作成・一覧・別ディレクトリへの展開と内容を確認する。外部ツールは同梱しない。
- RAR 実物、FreeDOS 配布 LHA の書き込み保護エラー、上書き確認と異常終了・部分展開、MS-DOS は実験結果に応じて明示する。外部ツール未提供時は成功扱いにしない。

実行結果: C89 単体テストと Open Watcom ビルド成功。FreeDOS + Unicorn で手元の LHA 2.55e による新規作成、既存書庫保護、一覧、別ディレクトリへの展開と内容保持を確認。不正な `BAD.LZH` を一覧したところ、LHA 2.55e は `no file` と表示しながら終了コード 0 を返した。終了コード 0 だけでは書庫の健全性を保証できない。

FreeDOS 配布版 LHA は今回の FDD のみの環境で `cannot open swap file c:\\cwsdpmi.swp` を表示して戻らなかった。以前の書き込み保護エラーとの同一性・原因は未確定。RAR 実物、上書き時のツール対話、異常終了・部分展開、MS-DOS は未検証。外部 LHA/RAR は同梱しない。

DOS テストには利用者が用意する LHA または RAR の DOS 実行ファイルと pc98-clean-bios の拡張 API が必要。

```sh
cc -std=c89 -Wall -Wextra -Werror -pedantic tests/test_archive.c -o /tmp/test-archive
/tmp/test-archive
/path/to/python tests/run_freedos_archive.py --clean-bios /path/to/pc98-clean-bios \
  --banks /path/to/banks --image /path/to/freedos98-min.img --exe MC98.EXE \
  --tool lha --binary /path/to/LHA.EXE
```
