# SPEC: 外部エディターの設定と復帰（Issue #8）

- `MC98_EDITOR` 環境変数で DOS の実行ファイル名またはパスを指定できる。未設定・空の場合は従来どおり VZ.EXE、VZ.COM をカレントディレクトリと PATH から順に検出する。
- 明示設定が見つからない場合は VZ へ黙ってフォールバックせず、理由を表示する。設定の再読込は F2。選択中の通常ファイルを単一引数としてエディターに渡す。ディレクトリ・空一覧は拒否する。
- 起動失敗・戻り値を表示し、外部プログラムの終了後は両パネルを再読込する。編集結果はエディター自身が保存する。設定・外部エディターは同梱しない。

# TEST

- 単体: 明示設定の検出・失敗、空／未設定の VZ.EXE・COM フォールバック、名前長と出力領域の境界。
- FreeDOS: テスト用 DOS エディターを環境変数で指定し、選択ファイルの編集・保存・終了後、一覧更新とファイル内容を確認。設定先不在、起動不能、F2 再検出も検証する。
- 実際の VZ、MS-DOS、引数に空白を含む特殊な DOS パスは別途検証する。

実行結果: C89 単体テストと Open Watcom ビルドに成功。FreeDOS + Unicorn で明示設定の不在、テスト用エディターの編集・保存・復帰、一覧更新、F2 後の再起動、未設定時の VZ.COM フォールバックを確認。既存の起動・ディレクトリ操作・名前変更も回帰成功。起動不能ファイルの実行試行は DOS 側が戻らず未完了。実 VZ・MS-DOS は未検証。

DOS テストには `as` / `ld` と、名前付きキー `press()` および `read_file()` を備えた pc98-clean-bios の拡張 API が必要。現行固定サブモジュールには未収録。

```sh
cc -std=c89 -Wall -Wextra -Werror -pedantic tests/test_editor.c -o /tmp/test-editor
/tmp/test-editor
/path/to/python tests/run_freedos_editor.py --clean-bios /path/to/pc98-clean-bios \
  --banks /path/to/banks --image /path/to/freedos98-min.img --exe MC98.EXE
```
