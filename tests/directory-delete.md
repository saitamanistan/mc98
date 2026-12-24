# SPEC: ディレクトリの再帰削除（Issue #2 の一部）

- F8/D は選択中のファイルまたはディレクトリを確認後に削除する。`..` は削除しない。ディレクトリでは中身を含む削除だと明示し、Y 以外は変更しない。
- 隠し・システム属性を含む内容を深さ優先で削除し、空にしてからディレクトリを削除する。パス上限、深さ上限（16 段）、検索・削除失敗時は直ちに中止し、部分削除の可能性を表示する。失敗後に兄弟や親の削除を続けない。
- 元に戻す機能はない。終了後は両ペインを再読込する。コピー・移動、属性の変更、復元やロールバックは本変更の対象外。

# TEST

- 正常: 空・入れ子、複数のファイル／ディレクトリ。子の削除後に親を削除する。
- 異常: 検索、ファイル削除、ディレクトリ削除の失敗で残りを処理しない。パス長・深さ上限で中止する。
- 操作: `..` と確認拒否では削除しない。FreeDOS 上で空・入れ子の削除と一覧更新を一時ディスクで検証する。

実行結果: C89 ユニットテストと Open Watcom ビルドに成功。FreeDOS(98) + Unicorn PC-98 で、取り消し、入れ子ディレクトリとファイルの削除、空ディレクトリの削除、無関係なファイルの保持を確認。`..` の UI 操作、DOS 上の読み取り専用やエラー注入、MS-DOS は未検証。

FreeDOS テストは pc98-clean-bios PR #337 のテスト API を利用する（MC98 PR #19 のサブモジュール、または同 PR の API を含むチェックアウトが必要）。例:

```sh
cc -std=c89 -Wall -Wextra -Werror -pedantic tests/test_directory_delete.c -o /tmp/test-directory-delete
/tmp/test-directory-delete
/path/to/python tests/run_freedos_delete.py --clean-bios /path/to/pc98-clean-bios \
  --banks /path/to/banks --image /path/to/freedos98-min.img --exe MC98.EXE
```
