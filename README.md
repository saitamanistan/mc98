# MC98

表示モードは F9 でメニューを開き、Enter で1画面・2画面を切り替えます。Esc でキャンセルできます。1画面では Tab で左右のパネルを切り替えます。F5 / F6 では反対側のパスをコピー先・移動先の初期値として表示し、編集後に確認します。

テスト用データFDIは `./build-fdi.ps1 -Watcom C:\path\to\watcom -CleanBios C:\path\to\pc98-clean-bios` で `dist/mc98-test.fdi` に生成します。Python と pc98-clean-bios の FAT イメージ作成ツールが必要です。FDI は DOS 起動ディスクではありません。

PC-98 の FreeDOS(98)・MS-DOS 向け2画面ファイルマネージャーの試作です。Open Watcom を指定して `./build.ps1 -Watcom C:\path\to\watcom` でビルドします。大切なデータに使う前に複製で確認してください。

F1 ヘルプ、F2 再読込・ツール再検出、F3 パス、F4 または Backspace で親へ、F5 コピー、F6 移動、F7 ディレクトリ作成、F8 削除、F9 表示モード切替メニュー、F10 終了。TAB でもペイン切替、上下キーまたは J/K で選択、Enter でディレクトリに入り、通常ファイルは内蔵ビューアで開きます。サブディレクトリ先頭の `..` を Enter で開いても親へ戻れます。

Shift 側は F1 先頭、F2 末尾、F3 前ページ、F4 次ページ、F5 内蔵ビューア、F6 展開、F7 書庫作成、F8 VZ 編集、F9 書庫一覧、F10 終了です。LHA.EXE/COM、RAR.EXE/COM、VZ.EXE/COM をカレントディレクトリと PATH から検出し、実行できる機能だけを Shift 側ガイドに表示します。F2 で再検出します。

ビューアは英数字・半角カナ・Shift-JIS の日本語テキストに対応します。上下キーで1行、SPACE/Enter と B でページ移動、`/` で ASCII の大文字・小文字を区別しない前方検索、N で次を検索、Q/Esc で閉じます。最新のスクロール・検索機能は DOS 上での動作確認が未完了です。

書庫一覧・展開は選択中の LZH/LHA または RAR ファイルを対象にします。展開先は反対側のペインです。作成は選択した単一ファイルを反対側のペインに新規書庫として保存し、拡張子 .LZH/.LHA または .RAR に応じた外部プログラムを実行します。既存書庫への追加や複数ファイルの選択には未対応。外部ツールの展開時の上書き確認はツール自身が扱います。

英数字の 8.3 ファイル名を想定します。F5/C と F6/M はファイルまたはディレクトリをコピー・移動し、既存の宛先を上書きしません。ディレクトリの宛先には絶対 ASCII 8.3 パスを使用します。F8/D は確認後、ディレクトリ内も含めて再帰削除します。失敗時は部分的に削除済みの場合があります。移動はコピー成功後に元を削除します。属性・時刻保持、日本語ファイル名、画面復元は未対応。各ペインの表示は最大200件です。

FreeDOS(98) と Unicorn PC-98 による DOS 結合テストは、pc98-clean-bios をサブモジュールとして利用します。最初に `git submodule update --init --recursive` を実行し、サブモジュールの手順に従って C コア、Python 環境、BIOS banks を用意してください。FreeDOS 起動イメージとビルド済み `MC98.EXE` は別途必要です。共通 API は pc98-clean-bios のコミットに固定しています。

```sh
git submodule update --init --recursive
/path/to/python tests/run_freedos.py --image /path/to/freedos98-min.img \
  --banks /path/to/bios-banks --exe MC98.EXE
python3 -m unittest discover -s tests -p 'test_freedos_runner.py' -v
```

サブモジュールの代わりに別のチェックアウトを使う場合は `--clean-bios /path/to/pc98-clean-bios` を指定します。入力イメージから一時ディスクを生成し、FreeDOS 起動、MC98 の一覧、ディレクトリ作成、DOS への復帰を確認します。元のイメージは変更せず、一時ディスクは実行後に削除します。`--slice` で画面確認間の命令数を指定できます。DOS や BIOS は同梱しません。実機・別 DOS での確認は別途必要です。

F3 のパス入力では、ドライブ文字（例: `C` または `C:`）だけを入力すると、そのドライブのルートを開きます。ドライブ一覧からの選択は未対応です。

S キーで操作中パネルの並び順を名前・サイズ・更新日時の昇順／降順に切り替えます。親ディレクトリとディレクトリは常に通常ファイルより先に表示されます。
