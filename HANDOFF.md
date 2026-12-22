- 2026-12-19 追記：仕様ズレ二巡目。v0.3.4（+0.0.1 済）。MISSION を番号付き手順リスト（目標＋手順＋JUDGE）に。FIRST MOVE 欄は手順に統合。11px 未満解消。状態：ビルド（Mac ネイティブ）・auval 合格・導入済み・ShotTest fails=0。共通部品は jpk-lab-core 0.1.19（JpkFlat.h: StepList / splitSteps / boldTerms、ArcKnob::setDialSize）。Windows 未確認。
# HANDOFF — 作業の現在地（Mix Balance Lab）

<!-- 受け取るAIはまずこのファイルと SPEC.md / DECISIONS.md を読むこと。
     作業を終えるAIは、下の「現在地」を更新してから離れること。 -->

## 現在地（手動/AI更新欄）
- 2026-12-23 追記：0.3.10（+0.0.1 済）。This track のメニューに Drum Loop を追加。build.sh 成功・auval 合格・導入済み、test/run.sh fails=0。ユーザーが DAW で確認済み（2026-12-23）。v0.3.10 としてリリース（Windows は実機未検証）。
- 2026-12-23 追記：0.3.9（+0.0.1 済）。This track に役割名と「使用中」を併記（承認済み）。0.3.8 の修正と合わせて mymix にコミット・push（リリースなし）。DAW 実機・Windows は未確認。
- 2026-12-23 追記：0.3.8（+0.0.1 済）。This track を選び直した時、前のトラックのメーター値が残る不具合を修正（BalanceHub::clearSlot、PluginProcessor の lastSlot）。build.sh（Universal）成功・auval 合格・導入済み、test/run.sh fails=0。DAW 実機・Windows は未確認。未コミット。役割で This track を選ぶ案は相談中（未実装）。
- 2026-12-20 追記：0.3.7（+0.0.1 済）。Windows(MSVC C4576)ビルド失敗の修正：PluginEditor.cpp のミッションコード表示行の複合リテラルを static 配列 kLv に置換（挙動不変）。ビルド・auval 合格・導入済み、test/run.sh fails=0、Mac pkg/zip（Universal）作成済み。Windows Actions と DAW 実機は未確認。
- 2026-12-20 追記：0.3.6（+0.0.1 済）。JpkFlat.h の boldTerms のヒープ破壊（範囲外書き込み）を修正（jpk-lab-core 0.1.22 と同じ最小パッチ。JpkFlat.h の他の差分は未同期）。ビルド・auval（Ms60）合格・導入済み、test/run.sh fails=0。DAW 実機は未確認。
- 2026-12-19 追記：0.3.5（+0.0.1 済）。jpk-lab-core 0.1.21 の MeterDSP.h を同期（VU −3 dB 補正。画面には VU を出していない）。ビルド・auval 合格・導入済み・test fails=0。
- 2026-12-18 追記（0.3.3）：Flat Instrument デザインへ全面刷新（DSP・パラメータID は変更なし。+0.0.1 済）。3カラム化（左ミッション/SOURCE、中央 8 ストリップ＋A/B・スナップショット・ジャンル、右 READOUT 表＋JUDGE）。SOURCE（DEMO/TRACK＋AUTO）追加。
- ビルド・確認（0.3.3）：build.sh（universal）成功、auval 合格、test/run.sh（ShotTest）fails=0（My Mix 検査含む）。 DAW 実機（AUTO 動作）・Windows は未確認。
- 2026-12-18 追記（v0.3.2）：Mac（Intel）へ導入済み・auval 合格。DAW 実機での聴き比べ・Windows は未確認。
- 2026-12-18 追記（v0.3.2・mymix）：Demo 出力を平均 −18／ピーク −6 dBFS 以内に（DemoBank::outGain、core DemoLevel.h）。test/run.sh fails=0。実測：8 トラック Flat 合計 ピーク −6.0／RMS −22.6。auval・DAW 実機・インストールは未実施。
- 2026-12-16 追記（ユーザー申告）：DAW 実機確認済み（「自分の曲」モード含む）。Windows は実機未検証のまま公開（README・リリース本文・サイトに未検証と明記済み）。下の「DAW 実機は未確認」等の記述は古い。
- 2026-12-16 記録整合（読み取り確認：git log/Releases）：MSN060 Balance 0.3.1 は main/mymix（79dc3fe）にコミット・push 済み、GitHub Release v0.3.1（Mac pkg/zip・Windows exe/zip）公開済み。残り：DAW 実機確認（8 インスタンス、Kick メーター）、Windows 実機確認。
- 2026-12-16 追記（v0.3.1）：「自分の曲」モード実装（mymix ブランチ、msn 306ca43 から）。SPEC.md「モード」参照。ShotTest の My Mix 検証 fails=0（レッスン側も fails=0）。フルビルド・auval・実機（DAW）は未確認。
- 最終更新：2026-12-16（060 を 8 トラック化）
- バージョン（CMakeLists.txt）：0.3.0（ブランチ `msn`、未コミット・未 push）
- ビルド・auval・実機確認：test/run.sh（ShotTest）35 項目すべて OK（フェーダー課題 27 件、停止時素通し、DAW 0 dB ビット一致、Kick メーター再現、Drum Loop が基準になる、A/B 音量差 0.1 dB）。build.sh Universal + auval PASS。DAW 実機は未確認
- いま取り組んでいること：8 トラック化の実装完了、ユーザー確認待ち
- 済んだこと（直近）：Roles.h（役割・グループ・既定順）、BalanceHub 8 トラック化、DemoBank.h（Hat／コード／パッド／オブリ／Drum Loop）、Missions.h（ミッション 11 件、ジャンル表拡張）、エディタ全面改修（役割メニュー、並べ替え、グループバッジ・色の濃さ）
- 次にやること：DAW 実機確認（8 インスタンス、Kick メーター）→ コミット・push・公開はユーザー確認後
- ハマっている点・注意：旧 Mix Balance Lab（main、Mbl1）は据え置き。ThirdParty/jpk-lab-core は直接編集しない

## 作業ログ（自動スナップショット・直近3件保持）
<!-- handoff.sh とライフサイクルフックがここを自動更新する。手で消さない。 -->
<!-- AUTO-SNAPSHOT-START -->
### スナップショット 2026-12-21 23:40
- CMake VERSION: `0.3.7` / AU導入済 (2026-12-21 19:26)
- ブランチ: `mymix`
- 未コミット変更: なし（clean）
- 直近コミット（5件）:
  - 0c76217 12-20 16:47 Sync vendored jpk-lab-core files with 0.1.22
  - 7607b90 12-20 09:31 0.3.7: fix MSVC C4576 compound literal in mission code label (no behavior change)
  - 8946e81 12-20 09:02 Docs: record 0.3.6, remove local paths and stale notes
  - 5930c93 12-20 09:02 0.3.6: VU -3 dB calibration (MeterDSP) and boldTerms out-of-range write fix (JpkFlat)
  - 470e1f2 12-19 10:47 Add flat UI screenshots (3)

### スナップショット 2026-12-15 19:27
- CMake VERSION: `0.1.1`
- ブランチ: `main`
- 未コミット変更: なし（clean）
- 直近コミット（5件）:
  - fde9ac8 12-12 15:35 Merge core-migration: use jpk-lab-core (0.1.1)
  - b886ca4 12-12 14:07 Mix Balance Lab 0.1.1: use jpk-lab-core for MeterDSP, StemSynth and ScalingEditor (identical code)
  - 798dc53 11-30 09:48 Prefer /Applications/Xcode.app and fall back to external SSD / Downloads
  - d5e6c3b 11-27 18:44 packaging: add Mac zip / pkg scripts used for v0.1.0
  - d57aed0 11-27 09:30 Initial release: Mix Balance Lab v0.1.0

### スナップショット 2026-12-07 17:18
- CMake VERSION: `0.1.0`
- ブランチ: `main`
- 未コミット変更:
  - `?? .claude/`
  - `?? .github/copilot-instructions.md`
  - `?? AGENTS.md`
  - `?? CLAUDE.md`
  - `?? DECISIONS.md`
  - `?? HANDOFF.md`
  - `?? SPEC.md`
  - `?? handoff-in.prompt.md`
  - `?? scripts/`
- 直近コミット:
  - 798dc53 Prefer /Applications/Xcode.app and fall back to external SSD / Downloads
  - d5e6c3b packaging: add Mac zip / pkg scripts used for v0.1.0
  - d57aed0 Initial release: Mix Balance Lab v0.1.0
<!-- AUTO-SNAPSHOT-END -->
