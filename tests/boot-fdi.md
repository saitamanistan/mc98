# 起動可能なテスト FDI ビルド仕様とテストケース

## 仕様
- `make-fdi.py <files_dir> <output.fdi> <clean_bios_dir> [--boot-image <img_path>] [--autoexec]`
- `--boot-image` 未指定時は従来どおりデータ専用 FDI を生成する。
- `--boot-image` 指定時は `pc98-clean-bios/tests/freedos-boot/dos_test_harness.py` の `build_disk()` を使い、FreeDOS(98) 2HD 起動イメージに `files_dir` の通常ファイル（8.3 名）をパックして FDI ヘッダ（`0x1000` bytes、媒体 `0x90`、1024 B/s、8 spt、2 heads、77 cyl）を付与する。
- `--autoexec` 指定時は `AUTOEXEC.BAT` に `@ECHO OFF\r\nMC98.EXE\r\n\x1a` を書き込む。
- 出力後に `MC98.EXE` のバイト一致と `AUTOEXEC.BAT` の内容（`--autoexec` 時）を検証する。
- `build-fdi.ps1` は `-BootImage`（既定: `<CleanBios>\tests\freedos-boot\freedos98-min.img`）および `-NoAutoExec` スイッチで制御し、既定で MC98 自動起動のブート FDI を生成する。
- FreeDOS のカーネル等を含む生成イメージは Git 管理外（`dist/` 等）に出力し、コミットしない。

## テストケース
| 分類 | ケース | 期待結果 |
| --- | --- | --- |
| 正常系 | 最小構成 2HD FreeDOS 起動イメージ + `MC98.EXE` + `--autoexec` | FDI サイズが `0x1000 + 1261568` bytes、ヘッダが有効、`KERNEL.SYS` が先頭、`MC98.EXE` 一致、`AUTOEXEC.BAT` に `MC98.EXE` を含む |
| 正常系 | `--boot-image` 指定・`--autoexec` 未指定 | `AUTOEXEC.BAT` に `MC98.EXE` を含まずプロンプト待機 |
| 異常系 | 存在しない `--boot-image` | 例外（非 0 終了） |
| 異常系 | ジオメトリ不正（サイズ不一致）な `--boot-image` | `ValueError`（非 0 終了） |
| 境界値 | 空きセクタを超えるファイル群 | `ValueError`（非 0 終了、ファイル容量超過） |

## 実行結果
- 2026-12-25 10:50 JST: `python3 -m unittest discover -s tests -p 'test_*.py' -v` 実行、全 8 件合格（`test_make_fdi.py` の正常系 2 件・異常系 2 件・境界値 1 件を含む）。
- `make-fdi.py ... --boot-image freedos98-min.img --autoexec` で `develop-build/dist/mc98-test.fdi`（1,265,664 bytes）を生成し、`MC98.EXE`（35,614 bytes）および `AUTOEXEC.BAT`（`@ECHO OFF\r\nMC98.EXE\r\n\x1a`）を検証済み。
- 未実施: 生成した `mc98-test.fdi` の pc98-gui / 実機での起動・自動起動確認。
- 補足: `develop-build/` の変更はまだコミット／プッシュしていない（`mc98-test.fdi` 自体はコミット対象外）。
