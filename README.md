# Mix Balance Lab（JUCE プラグイン）

by Johan Plus Kei — Kick / Bass / Snare / Vocal（Lead Synth）の4トラックを「① Input Gain で同じ音量に揃え → ② Main Fader でジャンルごとの音量差を作る」実践的なミックス手順を、VU・Peak・RMS・LUFS-M を見ながら学べる VST3 / AU / Standalone プラグインです。

![Mix Balance Lab - 4K Solid-State & Target Gate](docs/screenshot-main.png)

![Mix Balance Lab - 73 Class-A & Anchor Delta](docs/screenshot-anchor.png)

🔗 **学習ラボ・解説ページ / Learning labs & articles：** [Learning labs（GitHub Pages）](https://kazufumi01.github.io/) ・ [目次・解説記事（Seesaa・日本語）](https://jpk.seesaa.net/article/521891797.html)

## ⬇️ ダウンロード / Download

**[最新版をダウンロード / Download latest](https://github.com/kazufumi01/MixBalanceLab/releases/latest)** — 無料配布中 / Free

| | 手動インストール（おすすめ） | インストーラー |
|---|---|---|
| **Mac**（macOS 11+, Apple Silicon / Intel） | [`MixBalanceLab-0.1.0-mac.zip`](https://github.com/kazufumi01/MixBalanceLab/releases/latest/download/MixBalanceLab-0.1.0-mac.zip) | [`MixBalanceLab-0.1.0-mac.pkg`](https://github.com/kazufumi01/MixBalanceLab/releases/latest/download/MixBalanceLab-0.1.0-mac.pkg) |
| **Windows**（10 / 11, 64bit）⚠️未検証 | [`MixBalanceLab-0.1.0-win64.zip`](https://github.com/kazufumi01/MixBalanceLab/releases/latest/download/MixBalanceLab-0.1.0-win64.zip) | — |

- インストール方法：**[INSTALL.md](INSTALL.md)**（日本語 / English）
- ⚠️ **Windows 版は実機での動作確認ができていません**（自動ビルドで作成。VST3 と Standalone）。 / The Windows build is untested on real hardware.
- Apple の公証・Windows のコード署名をしていないため、初回のみ警告が出ます。
- 不具合・要望は [Issues](https://github.com/kazufumi01/MixBalanceLab/issues) へ。

---

## 主な機能 / Features

- **4トラック自動連携（`BalanceHub`）＆ 単体内蔵4ステム**
  - DAW の4トラックに挿すだけで、どのトラックの画面からも全4chのメーター確認・Input Gain／Main Fader 操作・Solo/Cut が可能（`Solo`/`Cut` はセッション保存時に自動リセットしバウンス事故を防止）
  - 単体トラックや Standalone でも **4Stem** を ON にすれば、5種類の演奏・音色バリエーション（Pop 96 / Dance 116 / R&B 84 / Rock 124 / Trap 92）ですぐ練習可能
- **3方式切替メーターブリッジ**
  - **① Target Gate**: 4連アナログ VU ＋ Peak / RMS / LUFS-M バーと許容幅ターゲット帯
  - **② Anchor ΔdB**: 基準トラック（Kick 等）に対する相対音量差と `ΔVU` / `ΔPeak` を並列表示
  - **③ Crest Matrix**: Peak・RMS・LUFS-M・VU換算の4指標を4トラック横断で折れ線重ね描き
- **実機コンソール比率のチャンネルストリップ ＆ 4種の卓外装＋Console Color**
  - `STEP 1`（Input Gain で同音量揃え＋`自動揃え`ボタン）→ `STEP 2`（Main Fader でジャンル別バランス＋`ジャンル一括`ボタン）
  - 9ジャンル（`Flat` / `J-Pop` / `K-Pop` / `R&B` / `EDM` / `Hip-Hop` / `Rock` / `Indie Pop` / `Indie Rock`）に連動して `Lab Reference` / `4K Solid-State` / `73 Class-A` / `US Discrete` に切替（`COLOR` ON で1次 ADAA サチュレーション＋微細EQを付加、OFF で完全ビット一致バイパス）
  - トラック名・役割変更（スクリブルテープクリック）、並び順入替（`◂`/`▸`）、5秒間ホールド判定（`JUDGE`）、`Blind` 耳トレ、`Snapshot A/B/C`（`音量揃えて比較`付き）、右側開閉式解説パネル（日本語 / English）

---

## ビルド / Build

```bash
./build.sh            # 手元の JUCE（~/Documents/jpkplugins/JUCE）を使用
```

- テスト実行：`./test/run.sh`（DSP 検証 + UI スクリーンショット撮影）
- Windows は GitHub Actions（`.github/workflows/build-win.yml`、手動実行）で VST3 / Standalone をビルド

## ライセンス / License

JUCE は **Starter ライセンス** で使用。ソースコードは学習目的で公開しています。無断での再配布・販売はできません（All rights reserved）。
VST3 SDK / VST is a trademark of Steinberg Media Technologies GmbH.
