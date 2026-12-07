# ReviComp 2A

Optical levelling amplifier by keiso, in the style of a classic
LA-2A-type hardware compressor. The product name and GUI do not use
any hardware trademark; the classic unit is the sonic model only.

- Fixed ~10 ms attack (part of the model, not a knob)
- Two-stage, history-dependent release: a fast component that
  recovers about half the reduction in ~60 ms plus a slow component
  (0.5 s to several seconds) whose length grows with how long and
  how deeply the compressor has been working (optical memory)
- Controls: Peak Reduction (0-100 %), Gain (0 to +40 dB),
  Compress / Limit mode, Mix (default 100 %), ON/OFF with a ~40 ms
  crossfade (DSP keeps running while bypassed)
- Gentle tube-style saturation, applied in a 2x oversampled stage
  only; stereo-linked gain reduction; VU-like GR meter
- 12 factory presets, user preset save/delete ("User: <name>"),
  A/B comparison with A->B copy (persisted in the DAW project)

Formats: VST3 / AU / Standalone (JUCE 8.0.10).
Minimum macOS: Intel 10.13 or later / Apple Silicon 11 or later
(deployment target 10.13, verified with vtool after a Mac build).

Status: v1.0.0 Mac build succeeded on 2026-12-07 (GitHub Actions
Run #1, artifact ReviComp2A-macOS). Minimum macOS verified with
vtool: Intel 10.13 / Apple Silicon 11.0 for VST3, AU and Standalone.
DAW check by the user is pending. See SPEC.md and PROGRESS.md.

## 手順

### 1. Actions でビルドを実行する

- ファイルをアップロード（main ブランチへの push）すると自動でビルドが始まります
- 手動実行は、リポジトリの **Actions** タブ →「Build macOS plugin」→「Run workflow」

### 2. 成果物をダウンロードする

1. Actions タブで完了した実行（run）を開きます
2. ページ下部の **Artifacts** から `ReviComp2A-macOS` をダウンロードします（要GitHubログイン）
3. zip を展開すると、中に次の2つが入っています
   - `ReviComp 2A.vst3`
   - `ReviComp 2A.component`

### 3. Mac にインストールする

| ファイル | コピー先 |
|---|---|
| `ReviComp 2A.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |
| `ReviComp 2A.component` | `~/Library/Audio/Plug-Ins/Components/` |

すでに古い版が入っている場合は、先に古い版を削除してからコピーしてください。

### 4. 隔離属性を外す（未署名ビルドのため必要）

そのままコピー＆ペーストで使えます。

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"ReviComp 2A.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"ReviComp 2A.component"
```

### 5. DAW で確認する

1. Studio One などの DAW を起動します（起動時にスキャンされます）。すでに起動していた場合はプラグインの再スキャンを実行してください
2. エフェクト一覧に **ReviComp 2A**（keiso 製）が表示されれば成功です
3. Peak Reduction／Gain の効き、GRメーター、長く深くかけた後にリリースの尾がゆっくり戻るか（光のメモリ効果）、ON/OFF でプチノイズが出ないかを確認してください

## Changelog

### v1.0.1

- Fixed the A/B copy button (between the A and B buttons) showing
  "..." instead of the arrow in some DAW/font environments: the
  label is now the ASCII character ">" (was U+2192), and the button
  is slightly wider (22 -> 28 px). Function unchanged (Copy A to B).
  Source only for now; the Mac build follows on the next build run.

### v1.0.0 (2026-12-07)

- First release. Mac build succeeded (GitHub Actions Run #1).

## Licence

AGPLv3. See LICENSE.
