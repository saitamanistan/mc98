# MC98 リリース手順

## 自動リリース（GitHub Actions）
`v*` 形式のタグ（例: `v0.1.0`）を push すると、`.github/workflows/release.yml` が以下を自動実行する。

1. `vendor/pc98-clean-bios` サブモジュールを含めてチェックアウト
2. 全 C89 単体テスト（`tests/test_*.c`、`gcc -std=c89 -Wall -Wextra`）と Python 単体テストを実行
3. Open Watcom v2（Linux x64）で `MC98.EXE` をビルド
4. `make-fdi.py` でデータ専用 2HD FAT12 FDI（`dist/MC98.fdi`、FreeDOS カーネル非同梱）を生成・検証
5. GitHub Release を作成し、`MC98.EXE`・`MC98.fdi`・`README.md` を添付

## ライセンス上の注意
- GitHub Release に添付する `MC98.fdi` はデータ専用であり、FreeDOS(98) カーネル等は含まない。
- テスト用の起動可能 FDI（`mc98-test.fdi`）はローカルで `build-fdi.ps1` / `make-fdi.py --boot-image ...` を用いて生成し、Git やリリース資産に含めない。

## テスト観点
| 分類 | 確認項目 | 期待結果 |
| --- | --- | --- |
| 正常系 | YAML 構文とジョブ構成 | 構文エラーなし、`permissions: contents: write` |
| 正常系 | ローカル同等手順での `MC98.fdi` 生成 | `MC98.EXE` 一致検証通過、FDI サイズ `0x1000 + 1261568` bytes |
| 境界値 | 非 `v*` タグ / 通常 push | リリースジョブは発火しない |
