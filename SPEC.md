# SPEC — Mix Study Note 060 Balance（msn ブランチ。旧 Mix Balance Lab 0.1.1 は main に据え置き）

<!-- このファイルは「何を作るか」の正本。仕様が変わったらここを直す。経緯は書かない（DECISIONS.mdへ）。 -->

## 概要
- DAW 表示名：MSN060 Balance／UI：Mix Study Note 060 Balance ＋ by Johan Plus Kei ＋ バージョン
- 種別：AU / VST3 / Standalone、ステレオ（モノ可）エフェクト
- 識別情報：フォルダ `MixBalanceLab` / ver `0.3.0` / PLUGIN_CODE `Ms60` / 製造者 `Jpkl` / BUNDLE_ID `com.jpk.msn060`
- 一行で言うと：フェーダーだけで 8 トラック（Kick／Snare／Hi-Hat／Bass／Inst 1〜3／Vocal(Lead)）のジャンル別バランスを作る練習。基準（Kick、なければ Drum Loop）比のラウドネス差で採点。

## トラックと役割
- 8 トラック（id 0〜7）：Kick, Bass, Snare, Hi-Hat, Vocal, Inst 1, Inst 2, Inst 3。各ストリップのメニューで役割を割り当て直せる（Kick／Snare／Hi-Hat／Drum Loop／Bass／Vocal／Inst 1〜3／Off）。
- 表示順（既定）：Kick, Snare, Hi-Hat, Bass, Inst 1, Inst 2, Inst 3, Vocal（実際の MIX で多い並び）。◀▶ で並べ替え、「役割・並びを初期化」で戻す。
- This track（slot）の選択は Track 番号のまま。ボタンは「TRACK 3 · Snare」、メニューは「Track 3 — Snare」で、他のインスタンスが使うトラックには「使用中」を付ける（0.3.9）。どのトラックも Drum Loop 役でないときは、メニュー末尾に「Drum Loop」を出す。選ぶと DRUMS AS ONE LOOP と同じ切替をして、このインスタンスは Track 1 になる。Track 1 を他が使っているときは選べない（0.3.10）。
- Drum Loop：Kick／Snare／Hi-Hat が混ざった 1 本。割り当てると基準が Kick の代わりに Drum Loop になる。「ドラムを 1 本のループに」ボタンで一括設定。
- 音量グループ（色の濃さ＝グループ、色相＝楽器種別）：A 土台と主役＝Kick／Bass／Snare／Vocal／Drum Loop（濃さ 100 %）、B 伴奏の中心＝Hi-Hat／Inst 1（約 70 %）、C 彩り＝Inst 2（パッド）／Inst 3（オブリ・FX）（約 45 %）。B・C の許容は A の 1.5 倍。

## 画面（Mix Study Note 共通レイアウト 1400×800）
- ヘッダー・左カード・右列は 010／020／025／065 と同じ配置。右列＝メーター表（LUFS／基準比／目標、表示順 8 行）＋判定（［判定する］［答え合わせ］横並び）
- 左カード下：AUDIO SOURCE（DAW 8-Track／Demo、DAW ならこのインスタンスの担当トラック、Demo ならパターン＋▶）、BALANCE SETUP（音量をそろえて聴く、数値を隠す）、ヒント
- 中央上：8 ストリップ（役割メニュー、◀ グループバッジ ▶、S／CUT、レベルメーター、基準比スケール ±9 dB＝自分の値は役割色・目標は金線、縦フェーダー −24〜+12 dB、数値：基準比／目標／LUFS）
- 中央下：A/B（A お手本＝目標バランス／B 自分、音量そろえ）、スナップショット A/B/C、全フェーダー 0 dB、ドラムループ化・レイアウト初期化、グループ凡例、目標バランス表示（自由練習ではジャンルボタン 9 個）

## ミッション（許容＝上級値 × 1.5／1.25／1.0）
- 1-1 崩れたトラックを Flat に（1〜7 番のどれか 1 本に ±3〜8 dB の録音レベル誤差、Demo のみ、上級 ±0.4）
- 2-1 グループ A を作る：J-Pop（A のみ採点、上級 ±0.4）、2-2 B・C を足す：J-Pop（全 8 本、±0.5）、2-3 K-Pop、2-4 Hip-Hop、2-5 Rock（全 8 本、±0.5）
- 3-1 耳で再現・大きな違い（J-Pop／R&B／Rock）、3-2 近いジャンル（K-Pop／R&B／Hip-Hop）、3-3 全ジャンル（Demo のみ、上級 ±0.7）。目標は答え合わせまで隠す
- 4-1 Indie Pop → Indie Rock（上級 ±0.35）
- 9-1 自由練習：8 トラック・ハブ（判定なし）
- ジャンル表（基準比 dB：Bass／Snare／Vocal／Hat／Inst1／Inst2／Inst3）：Flat 0…、J-Pop −1.5/+0.5/+3.0/−3.0/−2.5/−5.0/−5.0、K-Pop −0.5/+0.5/+1.5/−2.5/−2.0/−4.5/−4.0、R&B +0.5/−1.5/+2.0/−3.5/−3.0/−4.0/−5.5、EDM −0.5/−1.0/−1.0/−2.0/−3.0/−5.0/−3.5、Hip-Hop −0.5/−1.0/+1.0/−3.0/−3.5/−5.5/−5.0、Rock −1.0/+1.5/+1.0/−3.5/−1.5/−5.5/−4.5、Indie Pop −0.5/0/+1.5/−3.0/−2.0/−4.5/−4.5、Indie Rock 0/+1.0/−0.5/−3.0/−1.0/−5.0/−5.5。Drum Loop は 0。

## 方式
- 採点：各トラックのフェーダー後ラウドネス（K 特性、100 ms ブロックの移動窓：Demo はループ 1 周、DAW は 3 秒で無音ブロックを除外）から基準を引いた値を、その役割の目標と比較。Solo／Cut・Loudness Match の前で計測
- 判定はボタン押下。最後に操作してから「窓の長さ＋0.2 秒」待って確定。点数を常に表示オプションあり
- Demo：Kick／Bass／Snare／Lead は StemSynth、Hi-Hat／Inst 1（コード）／Inst 2（パッド）／Inst 3（オブリ）／Drum Loop は DemoBank.h で生成。すべて −16 LUFS に校正。合計出力 −12 dB。A/B は両方を Flat のラウドネスへ補正
- DAW 8-Track：トラックごとに 1 インスタンス、共有ハブでどの画面からも 8 本を操作。0 dB・補正なし・発音時はビット単位で素通し。Demo 選択のまま停止中でも自分の入力は素通しかつ計測する（Kick メーター不反応の修正）。Solo／Cut は保存しない
- 共通コア：jpk-lab-core 0.1.3（ThirdParty/jpk-lab-core、直接編集しない）

## パラメータ
- source（0 DAW／1 Demo、既定 Demo）、slot（0〜7）、fader（DAW の自トラック）、stemFader0〜7（Demo）、genre、loudMatch（既定 ON）。状態保存：role0〜7、ord0〜7

## モード：自分の曲／練習（v0.3.1）
共通仕様：Claude ドキュメント「MSN共通仕様案：自分の曲モード」（2026-12-16 承認、060 は 8 トラックまで）。部品は jpk-lab-core 0.1.5 `MyMix.h`。
- 切替：ヘッダー左の［自分の曲］［練習］。DAW は新規挿入も保存セッションの再開も「自分の曲」、Standalone は「練習」。共有設定 `MSN.openInLessons` が true なら DAW も練習で開く。モードは uiState の `mode`。
- 自分の曲：トラックごとに 1 インスタンス（8 トラックまで、共有ハブは従来どおり）。出力は DAW 音声に自分のフェーダーだけ（0 dB はビット一致。Loudness Match は出力に効かない）。Demo・判定・点数・A/B・ミッション欄はなし。エンジンは従来の 9-1（判定なし）で、練習の一覧からは外した。
- ジャンルボタン：自分の曲ではフェーダーを動かさず、ガイドの目安（金線）を選ぶだけ（Flat は目安なし）。練習では従来どおりフェーダーを置く。
- ガイド（目安・点数ではない。しきい値は暫定）：各トラックの「基準比 − ジャンル目安」が 1.5 dB 超で黄、3 dB 超で赤。このトラックの True Peak が −1 dBTP 超で赤。基準（Kick か Drum Loop）がないと基準比は出ない。
- 練習に入ると fader／stemFader0〜7／genre と、役割・並びを uiState（`mySnapshot`、`myRoles`、`myOrder`）に退避して Demo の課題に入り、戻ると復元。練習で保存したセッションは「自分の曲」で退避した値のまま開く。
- 制約：役割・並びは共有ハブなので、同じ DAW の他の 060 インスタンスにも影響する（練習に入ると全インスタンスの役割・並びが初期化される。戻ると各インスタンスが自分の退避値を戻す）。

