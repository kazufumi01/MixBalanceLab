# Mix Balance Lab — インストール方法 / Installation

> **無料配布中 / Free.** macOS 11+（Apple Silicon / Intel）対応。
> **Windows 版は自動ビルドのみで、実機での動作確認ができていません。** / **The Windows build compiles via CI but has NOT been tested on a real Windows machine.**
> 不具合は [Issues](https://github.com/kazufumi01/MixBalanceLab/issues) へお知らせください。

---

## 日本語

### Mac（macOS 11 以降・Apple Silicon / Intel）— 手動（zip）

1. zip をダブルクリックで展開。
2. Finder で option キーを押しながら「移動」メニュー › 「ライブラリ」を開き、次へドラッグでコピー（フォルダが無ければ作成）：
   - `Mix Balance Lab.component` → `ライブラリ/Audio/Plug-Ins/Components`
   - `Mix Balance Lab.vst3` → `ライブラリ/Audio/Plug-Ins/VST3`
   - `Mix Balance Lab.app` → `アプリケーション`（単体で使う場合のみ）
3. ターミナルで次の1行を実行（Apple の公証をしていないため、検疫フラグを外す）：
   ```bash
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"Mix Balance Lab.component" ~/Library/Audio/Plug-Ins/VST3/"Mix Balance Lab.vst3" /Applications/"Mix Balance Lab.app"
   ```
4. DAW を再起動して再スキャン。

### Windows（10 / 11・64bit）— 未検証

1. 展開前に zip を右クリック › プロパティ › **「許可する」** にチェック › OK。
2. 展開した `Mix Balance Lab.vst3` フォルダを丸ごと `C:\Program Files\Common Files\VST3` へコピー。
3. DAW で再スキャン。

---

## English

### Mac (macOS 11+, Apple Silicon / Intel) — Manual (zip)

1. Unzip the archive.
2. Copy the plug-ins into your user Library (`Option` + Finder `Go` > `Library`):
   - `Mix Balance Lab.component` → `Library/Audio/Plug-Ins/Components`
   - `Mix Balance Lab.vst3` → `Library/Audio/Plug-Ins/VST3`
   - `Mix Balance Lab.app` → `/Applications` (optional standalone)
3. Remove the quarantine attribute in Terminal:
   ```bash
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"Mix Balance Lab.component" ~/Library/Audio/Plug-Ins/VST3/"Mix Balance Lab.vst3" /Applications/"Mix Balance Lab.app"
   ```
4. Restart your DAW and rescan plug-ins.

### Windows (10 / 11, 64-bit) — Untested on real hardware

1. Copy `Mix Balance Lab.vst3` into `C:\Program Files\Common Files\VST3`.
2. Rescan plug-ins in your DAW.
