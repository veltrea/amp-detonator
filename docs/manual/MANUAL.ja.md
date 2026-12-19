# Detonator マニュアル（MPC 用ハイゲイン・ギターアンプシミュレーター）

[English](MANUAL.md)

## 概要

Detonator は、Akai MPC スタンドアロン機と MPC Sample で動くエフェクトプラグインです。ギターやベースの音を、ハイゲインのアンプとキャビネットを通したような音にします。MPC 本体の Amp Sim では出しにくい、強く歪んだ音を作れます。

Robin E. R. Davies さんの [ToobAmp](https://github.com/rerdavies/ToobAmp)（MIT ライセンス）をベースにしています。ToobAmp に含まれる真空管の歪み段・トーンスタック（JCM800 / Bassman / Baxandall）・ノイズゲート・17 種類の内蔵キャビネット IR を使い、パワー段の sag やユーザー自身の WAV 形式 IR 読み込みと合わせて、AMP と CAB の 2 画面で操作できるようにまとめました。

MPC のプラグインの一覧とフォルダでは、アンプのプラグインをまとめて並べるために、先頭に「AMP」を付けた「AMP Detonator」（フォルダ名 `veltrea - VST - AMP Detonator`）と表示されます。

- 無料です。ソースコードも公開しています（MIT ライセンス）

## 動作環境

- MPC OS 3.10.1 以降が必要です。それより古い OS はプラグインのフォルダを読み込みません
- 外部プラグインを有効にしてください: Preferences → Enhancements (Beta) → Enable Enhancements and External Plugin Support
- MPC Sample では、Knob FX として使えます（ファームウェア 1.4.0 以降）
- 動作確認は MPC One で行っています

**サポート・お問い合わせについて：** Detonator は非公式のサードパーティ製プラグインであり、Akai（inMusic）および ToobAmp の作者とは関係ありません。不具合や使い方について Akai のサポートや ToobAmp の作者へ問い合わせないでください。また、プラグインの不具合で MPC が止まることもあるため、プロジェクトはこまめに保存してください。

## インストール方法

フォルダを `VST2 Plugins` にコピーし、MPC の設定を 2 つオンにします。

1. [Releases](https://github.com/veltrea/amp-detonator/releases) から `detonator-0.9.0-mpc.zip` をダウンロードして展開します。
2. 中にある `veltrea - VST - AMP Detonator` フォルダを、MPC のドライブの `VST2 Plugins` フォルダにコピーします。
   - ドライブは SD カード・USB メモリ・MPC の内蔵ドライブのどれでもかまいません
   - `VST2 Plugins` フォルダはドライブの最上位に置きます。無ければ作成してください
   - フォルダ名は変えないでください。MPC はこの名前でプラグインを探します
   - `Content` フォルダにはキャビネットの IR が入っています。フォルダごとコピーしてください

   ```
   （ドライブの最上位）
   └ VST2 Plugins
      └ veltrea - VST - AMP Detonator
         ├ plugin.json
         ├ version.xml
         ├ Content
         └ VST
   ```

3. MPC で **Preferences → ENHANCEMENTS** を開き、次の 2 つにチェックを入れます。
   - **ENABLE ENHANCEMENTS**
   - **EXTERNAL PLUGIN SUPPORT**
4. ドライブを MPC に接続します。プラグインが表示されないときは、MPC を再起動してください。

MPC OS のバージョンの確認方法と、この設定画面は、[MPC で外部プラグインを使えるようにする準備](https://veltrea.github.io/mpc-plugin-setup-guide/README.ja.html)に画像付きで載っています。

## トラックへの読み込み方

Detonator はエフェクトプラグインなので、トラックのインサートに読み込みます。ギターやベースを録音したオーディオトラックのほか、プログラムやパッドのインサートにも入れられます。

1. 本体の **Menu** ボタンを押し、**TRACK MIXER** をタップします。
2. トラックミキサーで、Detonator を入れたいトラックを選び、下の **EFFECTS** タブをタップします。
3. **INSERTS** の空いている欄（**NO EFFECT**）をダブルタップします。
4. プラグインの一覧が開きます。**External Plugins → veltrea → AMP Detonator** を選んで **SELECT** をタップします。
5. Detonator がインサートに読み込まれます。

入力したギターの音に直接かけるときは、オーディオトラックのインサートに入れてください。

## プラグイン画面の開き方

Detonator を入れたインサートの欄から、Detonator の画面を開きます。

画面の下にある **AMP** と **CAB** のボタンで、2 つのページを切り替えます。

## 画面の構成とパラメーター

### AMP ページは、アンプヘッドの前面を模したページです

![AMP ページ](images/01_amp.png)

左から Gain・Bass・Middle・Treble・Presence・Sag・Gate のつまみが並びます。

| 番号 | 名前 | 範囲 | 初期値 | 内容 |
|---|---|---|---|---|
| 3 | Gain | 0〜10 | 6.0 | 歪みの量 |
| 5 | Bass | 0〜10 | 5.0 | トーンスタックの低音 |
| 6 | Mid | 0〜10 | 5.0 | トーンスタックの中音 |
| 7 | Treble | 0〜10 | 5.0 | トーンスタックの高音 |
| 9 | Presence | 0〜10 | 5.0 | パワー段のあとの高音（3 kHz で ±8 dB） |
| 10 | Sag | 0〜10 | 3.0 | 強く弾いたときに音が詰まる感じ |
| 1 | Gate | Off、−80〜−30 dB | −70 dB | ノイズゲートのスレッショルド。いちばん下まで下げると Off になります |

### CAB ページは、プリアンプ設定とキャビネットを選ぶページです

![CAB ページ](images/02_cab.png)

上の PREAMP の段に Input Trim・Stages・Stack・Low Cut、下の CABINET の段にフォルダ表示（Cab Folder）・キャビネット表示（Cab）・前/次ボタン（Cab Step）・Cab Mode・Cab Level・Output があります。

| 番号 | 名前 | 範囲 | 初期値 | 内容 |
|---|---|---|---|---|
| 2 | Input Trim | −12〜+12 dB | 0 dB | アンプに入るレベル。上げるほど強く歪みます |
| 4 | Stages | 2 Stages / 3 Stages | 3 Stages | 歪み段の数。2 Stages は軽く、歪みも控えめです |
| 8 | Stack | JCM800 / Bassman / Baxandall | JCM800 | トーンスタックの回路 |
| 13 | Low Cut | 20〜200 Hz | 80 Hz | アンプの前で低音を削ります。上げると低音が締まります |
| 11 | Cab | 内蔵 17 種類・ユーザー IR / Off | Modern UK 2 | キャビネットの IR |
| 12 | Cab Mode | IR / EQ | IR | IR の畳み込み、または軽い EQ によるキャビネットの再現 |
| 14 | Cab Level | −12〜+12 dB | 0 dB | キャビネットのあとの音量の微調整 |
| 0 | Output | −40〜+6 dB | 0 dB | 出力レベル |
| 15 | Cab Folder | Built-in・My IRs・サブフォルダ・Off | Built-in | キャビネットのフォルダ切り替え |
| 16 | Cab Step | Prev / − / Next | − | キャビネットを 1 つ前・1 つ次へ送るボタン |

## キャビネット

Cab では、次の 17 種類のキャビネットと Off を選べます。

Modern UK 2・Modern US 2・Modern US 3・80s UK 2・80s US 2・Vintage UK 2・Vintage US 2・Speaker 2・Speaker 1・Modern UK 1・Modern US 1・Modern US 4・80s UK 1・80s US 1・Vintage UK 1・Vintage US 1・Radio

- 名前の末尾が「2」のものは中音と高音が比較的残り、「1」のものはより落ち着いた音になります
- どのキャビネットも低音が強めです。低音が多すぎるときは、Bass を下げる、Low Cut を上げる、Cab Mode を EQ にする、のいずれかを試してください
- キャビネットを切り替えたり、Off や EQ モードにしたりしても、音量が大きく変わらないようにそろえてあります。細かい音量の差は Cab Level で調整できます
- Cab Mode を EQ にすると、IR を使わずに軽い EQ でキャビネットの音を再現します。CPU の負荷を抑えたいときに使えます
### 自分のキャビネット IR を追加する

手持ちのキャビネット IR（WAV 形式、サンプリング周波数は自動変換、最初のチャンネルを使用。64 ビット浮動小数点の WAV は非対応）を、MPC のドライブの次のいずれかに置いてプラグインを読み込み直すと一覧に出ます。

- `VST2 Plugins/Presets/veltrea - VST - AMP Detonator/IR/`（プラグインを更新しても残ります）
- `VST2 Plugins/Cab IRs/`（veltrea のほかのアンププラグインと共通）
- プラグインの `Content/IR/User/`

ファイル数に上限はなく、選択した 1 つだけを読み込むため数が増えてもメモリと CPU の使用量は増えません。サブフォルダも 8 段まで自動で探し、CAB ページの **Cab Folder** でフォルダを選び、**PREV / NEXT** ボタンで 1 つずつ切り替えられます（3 つの置き場所に直接置いたファイルは「My IRs」に入ります）。プロジェクトはキャビネットをファイル名で覚えるため、あとからファイルを追加・移動しても同じキャビネットで開けます。利用許諾のある IR ファイルのみを使用してください。

## MPC Sample での使い方

MPC Sample では、エフェクトは Knob FX として使います。

1. microSD カードを入れた MPC Sample を USB でパソコンにつなぎ、**Project** 画面から **SD Card Access** モードに入ります。
2. パソコンに表示された SD カードの最上位の `VST2 Plugins` フォルダに、`veltrea - VST - AMP Detonator` フォルダをコピーします。
3. パソコンで SD カードを取り出してから、MPC Sample の **SD Card Access** モードを終了します。
4. **MIDI Config** の **Dev Enhancements (Beta)** で、**Dev Enhancements (Beta)** と **Custom Plug-In Support** をオンにします（最初の 1 回だけ）。
5. **FX Select** の一覧の下のほうに、Detonator が Knob FX として表示されます。

| つまみ | 通常 | SHIFT を押しながら |
|---|---|---|
| つまみ 1 | Gain | Gate |
| つまみ 2 | Treble | Bass |
| つまみ 3 | Output | Cab |

MPC Sample にはプラグインの画面が無いため、この 6 つ以外のパラメーターは初期の値のままになります。

## 信号の流れ

Input Trim → Low Cut → ノイズゲート → 真空管の歪み段（2 段か 3 段） → トーンスタック → パワー段（Sag） → Presence → キャビネット（IR / EQ） → Cab Level → Output

中ではモノラルで処理します。左右の入力を混ぜて 1 つにし、同じ音を左右に出します。

## アンインストール

`VST2 Plugins` の中の `veltrea - VST - AMP Detonator` フォルダを削除します。Detonator を使っていたプロジェクトは開けますが、Detonator の音はかからなくなります。

MPC が止まる、プラグインが一覧に表示されない、といったときも、このフォルダを削除して MPC を再起動してください。

以前の名前「HiGain Amp」や「AMP HiGain」のフォルダ（`veltrea - VST - HiGain Amp` など）が残っている場合、そのフォルダを使っていたプロジェクトは、Detonator には自動では切り替わりません。

## CPU 負荷と制限事項

- CPU の負荷を軽くしたいときは、Stages を 2 Stages にするか、Cab Mode を EQ にしてください
- MPC One での CPU 負荷は、Detonator 単独で測定できしだいここに載せます
- データホイールでは値を変えられません。画面のタッチか Q-Link つまみを使ってください
- 自分の IR ファイルは読み込めません

## ライセンスとクレジット

Detonator は MIT ライセンスで公開しています。

- Detonator: MIT ライセンス（Copyright (c) 2026 veltrea）
- ソースコード: https://github.com/veltrea/amp-detonator

Detonator は、以下のオープンソースソフトウェアとデータを使って制作しています。

- [ToobAmp](https://github.com/rerdavies/ToobAmp): MIT ライセンス（Copyright (c) 2020-2023 Robin E. R. Davies）。歪み段、トーンスタック、ノイズゲート、オーバーサンプリングのフィルター
- [FFTConvolver](https://github.com/HiFi-LoFi/FFTConvolver): MIT ライセンス（Copyright (c) 2017 HiFi-LoFi）。キャビネットの畳み込み。大浦拓哉さんの FFT を含みます
- キャビネットの IR 17 種類: Kristoffer Ekstrand（Adventure Kid Research & Technology）さん、[CC-BY-4.0](https://creativecommons.org/licenses/by/4.0/)
- MPC Plugin SDK のフレームワーク: MIT ライセンス（Copyright (c) inMusic Brands）
