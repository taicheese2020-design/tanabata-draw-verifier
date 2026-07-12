# TANABATA Draw Verifier

[![C17 CI](https://github.com/taicheese2020-design/tanabata-draw-verifier/actions/workflows/ci.yml/badge.svg)](https://github.com/taicheese2020-design/tanabata-draw-verifier/actions/workflows/ci.yml)

七夕イベント向けに作成した、**事前コミットした乱数キーを使って抽選結果を検証できる** C17 の小さなツールです。0〜120 の範囲から重複なしで 10 個の数字を選びます。

## 仕組み

1. `commitment_tool` が OS の乱数から 256-bit のキーを生成し、その SHA-256 値をコミット値として出力します。
2. 抽選前にコミット値だけを参加者へ共有します。
3. 抽選時にキーを開示します。抽選プログラムは SHA-256 値が事前のコミット値と一致することを確認してから、決定的に抽選します。
4. 同じキーとコミット値なら、誰でも同じ結果を再現できます。

この方式により、少なくとも「抽選後にキーを差し替えた」ことを検証できます。

## 構成

| ファイル | 役割 |
| --- | --- |
| `src/commitment_tool.c` | キーと SHA-256 コミット値を生成・検証するツール |
| `src/tanabata_draw_mac.c` | macOS 用の抽選プログラム |
| `src/tanabata_draw_win.c` | Windows 用の抽選プログラム |
| `src/tanabata_commitment.h` | SHA-256、16進数処理、決定的乱数生成 |
| `tests/test_sha256.c` | SHA-256 の既知ベクトルによるテスト |

## ビルドとテスト

macOS では次でテストと実行ファイルのビルドができます。

```sh
make test
make commitment-tool
make mac
```

`make test mac commitment-tool` で全てまとめて確認できます。GitHub Actions でも同じコマンドを実行します。

## 使い方

イベント運営者はまず `commitment-tool` を実行し、**コミット値だけ**を抽選前に公開します。抽選時に開示するキーを入力すると、`tanabata-draw-mac` は一致を確認して抽選を開始します。

生成される `tanabata_secret_key.txt` と `tanabata_commitment.txt` は `.gitignore` 対象です。秘密鍵は共有フォルダやリポジトリに置かず、抽選まで安全な場所で保管してください。

## 注意

学習・イベント用途の実装です。法的な抽選、選挙、金銭を伴う用途など、高い保証が必要な場面には使用しないでください。

macOS 版は C17 でビルド・テスト済みです。Windows 版は Windows の C コンパイラと `bcrypt` ライブラリを想定しています。

## License

[MIT](LICENSE)
