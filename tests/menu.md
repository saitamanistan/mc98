# SPEC: MC 形式のメニューとキー（Issue #5）

- 最上段に Left / File / Command / Options / Right を表示し、F9 でメニューに入る。左右（または H/L）でメニューを循環し、上下（または K/J）で項目を循環、Enter で実行、Esc でキャンセル。メニューを開閉するだけではパネルを更新しない。
- Left/Right は指定パネルのパス変更・更新、File は表示、編集、コピー、移動、作成、削除、名前変更、Command は操作中パネルのパス、親、更新、Options は画面モードと色を提供する。既存機能の確認やエラーはそのまま使う。
- F3 は内蔵ビューア、F4 は VZ（なければ理由表示）、F9 はメニュー。G でパス、U / Backspace で親へ戻れる。F1 ヘルプと通常のファンクションキー表示は新しい割当と一致させる。Shift 側の機能は維持する。
- 外部エディターの設定は Issue #8 の範囲。ドライブ一覧は Issue #1 の範囲。

# TEST

- 単体: メニューごとの項目数、左右／上下循環、メニュー変更時の項目初期化、選択と Esc、境界値とキー割当。
- FreeDOS: F9 からのナビゲーション・キャンセル、Options のモード切替、Left/Right の対象パネル、F3 ビューア、F4 エディター未検出を検証する。
- 既存のディレクトリ操作・名前変更・終了確認を回帰する。MS-DOS と実機は別途確認する。

実行結果: C89 単体テストと Open Watcom ビルド成功。FreeDOS(98) + Unicorn で F9 の左右・上下・キャンセル、Options の画面切替、Right の更新、F3 ビューア、F4 の未検出案内、G パス入力、F10 終了を確認。既存の起動・名前変更・ディレクトリ操作も FreeDOS で成功。MS-DOS、実際の VZ、Shift キーの回帰は未検証。

メニューの DOS テストには、名前付き特殊キー `press()` を備えた pc98-clean-bios の拡張テスト API（Issue #338 の作業版）が必要。現行サブモジュールの固定コミットにはこの API はまだない。

```sh
cc -std=c89 -Wall -Wextra -Werror -pedantic tests/test_menu.c -o /tmp/test-menu
/tmp/test-menu
/path/to/python tests/run_freedos_menu.py --clean-bios /path/to/pc98-clean-bios \
  --banks /path/to/banks --image /path/to/freedos98-min.img --exe MC98.EXE
```
