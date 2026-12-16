# Mix Study Note 060 Balance — by Johan Plus Kei

**無料配布中 / Free.** VST3 / AU / Standalone（Mac: Apple Silicon / Intel）

フェーダーだけで 8 トラック（Kick／Snare／Hi-Hat／Bass／Inst 1〜3／Vocal）のジャンル別バランスを作る練習をするプラグインです。基準（Kick、なければ Drum Loop）との音量差で採点します。旧 **Mix Balance Lab** を作り直したものです。
Practise building genre balances for 8 tracks with faders only, scored by loudness relative to the Kick (or a drum loop). Rebuilt from **Mix Balance Lab**.

| 練習 / Lessons | 自分の曲 / My Mix |
|---|---|
| [![MSN060 Balance](docs/after_0.3.1_m21_judged.png)](https://github.com/kazufumi01/MixBalanceLab/releases/latest) | [![MSN060 My Mix](docs/after_0.3.1_mymix.png)](https://github.com/kazufumi01/MixBalanceLab/releases/latest) |
| 2-1 グループ A を作る（判定後）/ Build group A, judged | 自分の曲の 8 トラック / your own tracks |

- **自分の曲 / My Mix**（DAW の既定）：各トラックに 1 つずつ挿すと（8 トラックまで）、どの画面からも全トラックのフェーダーとラウドネスを見られます。ジャンルを選ぶと目安（金線）が出て、外れているトラックを黄・赤で知らせます（点数なし）。
  **My Mix** (default in a DAW): insert one per track (up to 8) to see and move every fader from any window. Pick a genre to show target marks; guide lights flag tracks that are off (no score).
- **練習 / Lessons**（Standalone の既定）：内蔵の 8 トラック Demo で、Flat 合わせ・グループ A → B・C・ジャンル別（J-Pop／K-Pop／Hip-Hop／Rock）・耳で再現などのミッション。［判定する］、［答え合わせ］で目標が分かります。
  **Lessons** (default in Standalone): missions on a built-in 8-track demo. Press **Judge**; **Reveal** shows the target balance.
- ダウンロード / Download: [Releases](https://github.com/kazufumi01/MixBalanceLab/releases/latest)
  - Mac（macOS 11+、AU / VST3 / Standalone）：`*-mac.pkg` インストーラー、または `*-mac.zip`（手動。zip 内の HOW_TO_INSTALL.txt を参照）
    Mac: `*-mac.pkg` installer, or `*-mac.zip` for manual install (see HOW_TO_INSTALL.txt).
  - Windows（10 / 11 64bit、VST3 / Standalone）：`*-win64.exe` インストーラー、または `*-win64.zip`（手動）
    Windows: `*-win64.exe` installer, or `*-win64.zip` for manual install.
- Mac 版は未公証です。pkg を開いて止められたら「システム設定 › プライバシーとセキュリティ」の「このまま開く」を押してください（macOS 14 以前は pkg を右クリック › 開く）。zip 版は初回にターミナルで検疫フラグを外します。
  Mac builds are not notarized: if the pkg is blocked, click **Open Anyway** in System Settings › Privacy & Security (macOS 14 or earlier: right-click the pkg › Open).
- **Windows 版は実機で動作未検証です**（自動ビルド、コード署名なし。「PC が保護されました」→「詳細情報」→「実行」）。不具合は Issues へ。
  **The Windows build is untested on real hardware** (automated build, not code-signed). Please report problems via Issues.
- 旧 Mix Balance Lab 0.1.0 は [v0.1.0](https://github.com/kazufumi01/MixBalanceLab/releases/tag/v0.1.0) からダウンロードできます（別のプラグインとして共存できます）。
  The previous Mix Balance Lab 0.1.0 stays available at [v0.1.0](https://github.com/kazufumi01/MixBalanceLab/releases/tag/v0.1.0) and can be installed alongside.

Mix Study Note シリーズは、番号順に立ち上げていくと卓の信号の流れどおりに MIX が進むように並べています（010 Gain & Meter → 020 Cleanup → 025 Dynamic Cleanup → … → 060 Balance → 065 Pan & Width → …）。
The Mix Study Note numbers follow the console signal flow, so opening them in order walks you through a mix.

- 学習ノート / Study notes: https://kazufumi01.github.io/ （初級 3 バランス / Basic 3 Balance）
- 日本語での解説はブログで → [jpk.seesaa.net](https://jpk.seesaa.net/) / Japanese tutorials on my blog: [jpk.seesaa.net](https://jpk.seesaa.net/)

© 2026 Johan Plus Kei. 無料で使えますが、無断の再配布・販売はできません（同梱の license.txt）。
Free to use; please do not redistribute or sell (see license.txt). Uses JUCE and the VST3 SDK; VST is a trademark of Steinberg Media Technologies GmbH.

---

## 開発メモ / Development
- ビルド：`./build.sh`（`--no-copy` でプラグインフォルダへコピーしない）
- テスト：`./test/run.sh`（DSP 検証 + UI スクリーンショット撮影）
- 配布 zip：`packaging/mac/build_zip.sh MixBalanceLab "MSN060 Balance" MSN060-Balance <ver>`
- インストーラー（Mac）：`packaging/mac/build_pkg.sh MixBalanceLab "MSN060 Balance" MSN060-Balance <ver> com.jpk.msn060`
- Windows：Actions の「Build Windows」を手動実行（release_tag に `v<ver>` で Release に添付）
- 仕様は SPEC.md、経緯は DECISIONS.md、現在地は HANDOFF.md
- 共通コード：ThirdParty/jpk-lab-core（jpk-lab-core/tools/vendor.sh で同期。ここでは編集しない）
