# Detonator マニュアル（MPC 用ハイゲイン・ギターアンプシミュレーター）

[English](MANUAL.md)

## 概要

Detonator は、Akai MPC スタンドアロン機と MPC Sample で動くエフェクトプラグインです。ギターやベースの音を、ハイゲインのアンプとキャビネットを通したような音にします。MPC 本体の Amp Sim では出しにくい、強く歪んだ音を作れます。

Robin E. R. Davies さんの [ToobAmp](https://github.com/rerdavies/ToobAmp)（MIT ライセンス）をベースにしています。ToobAmp に含まれる真空管の歪み段・トーンスタック（JCM800 / Bassman / Baxandall）・ノイズゲート・17 種類の内蔵キャビネット IR を使い、パワー段の sag、ユーザー自身の WAV 形式 IR 読み込みと合わせています。

さらに、アンプの前に置くブースター（TS9・DS-1・Dist+・RAT・Eb の 5 種類）と、キャビネットのあとに置くステレオのディレイとプレートリバーブを入れました。画面は AMP・BOOST・FX・CAB・EQ・FOOTSW の 6 ページです。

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

1. [Releases](https://github.com/veltrea/amp-detonator/releases) から最新の zip ファイルをダウンロードして展開します。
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

以前の版を入れていた MPC で画面が新しくならないときは、MPC を再起動してください。MPC はプラグインの画面の絵をため込むので、フォルダを入れ替えただけでは前の画面が出続けることがあります。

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

画面の下にある **AMP**・**BOOST**・**FX**・**CAB**・**EQ**・**FOOTSW** のボタンで、6 つのページを切り替えます。

## 画面の構成とパラメーター

### AMP ページは、アンプヘッドの前面を模したページです

![AMP ページ](images/01_amp.png)

上の段に Gain・Bass・Middle・Treble・Presence・Sag・Gate・Reverb のつまみが並びます。下の段に、上下に動くレバーが 3 つあります。BOOST（上が Off、下が On）、STAGES（上が 2 Stages、下が 3 Stages）、STACK（上が JCM800、真ん中が Bassman、下が Baxandall）です。レバーを向けたい位置を押すと切り替わります。左下の STANDBY と POWER のスイッチは飾りです。

| 番号 | 名前 | 範囲 | 初期値 | 内容 |
|---|---|---|---|---|
| 3 | Gain | 0〜10 | 6.0 | 歪みの量 |
| 5 | Bass | 0〜10 | 5.0 | トーンスタックの低音 |
| 6 | Mid | 0〜10 | 5.0 | トーンスタックの中音 |
| 7 | Treble | 0〜10 | 5.0 | トーンスタックの高音 |
| 9 | Presence | 0〜10 | 5.0 | パワー段のあとの高音（3 kHz で ±8 dB） |
| 10 | Sag | 0〜10 | 3.0 | 強く弾いたときに音が詰まる感じ |
| 1 | Gate | Off、−80〜−30 dB | −70 dB | ノイズゲートのスレッショルド。いちばん下まで下げると Off になります |
| 31 | Rev Mix | 0〜10 | 0.0 | リバーブの量。FX ページの PLATE REVERB の MIX と同じつまみです |
| 18 | Boost | Off / On | Off | ブースターのオンとオフ。ペダルの種類と音は BOOST ページで決めます |
| 4 | Stages | 2 Stages / 3 Stages | 3 Stages | 歪み段の数。2 Stages は軽く、歪みも控えめです |
| 8 | Stack | JCM800 / Bassman / Baxandall | JCM800 | トーンスタックの回路 |

### BOOST ページで、アンプの前に置くペダルを選びます

![BOOST ページ](images/02_boost.png)

ギターとアンプのあいだに、歪みのペダルを 1 台つなぐページです。アンプをさらに歪ませたいときや、低音を締めたいときに使います。AMP ページの Boost を On にすると音が変わります。Boost を Off にしているあいだはペダルの処理を止めるので、CPU を使いません。

| 番号 | 名前 | 範囲 | 初期値 | 内容 |
|---|---|---|---|---|
| 37 | Boost Type | TS9 / DS-1 / Dist+ / RAT / Eb | TS9 | ペダルの種類 |
| 19 | Boost Drive | 0〜10 | 2.0 | ペダルの歪みの量 |
| 20 | Boost Tone | 0〜10 | 5.0 | ペダルの音色。10 がいちばん明るい音です。Dist+ には音色のつまみが無いので、変わりません。Eb では Bright スイッチの代わりになります |
| 21 | Boost Level | −12〜+18 dB | +6 dB | ペダルからアンプへ送る音量。上げるほどアンプが強く歪みます |

5 種類のペダルは、どれも実物の回路をシミュレーションして作ったものです。ページの左に、選んだペダルの絵が出ます。ボタンでは、DS-1 を D3-1、RAT を MOUSE と表示します。

- **TS9:** 中音が持ち上がるオーバードライブです
- **DS-1:** 硬く明るい音のディストーションです
- **Dist+:** シンプルなディストーションです。音色のつまみはありません
- **RAT:** 太く荒い音のディストーションです
- **Eb:** EP ブースターを元にしたクリーンブースターです。Drive は本物の 1 つだけのつまみに当たり、音を約 +4 dB から +16 dB まで大きくします。Tone は 0 が Bright スイッチを切った音、10 が入れた音です

### FX ページは、ディレイとリバーブのページです

![FX ページ](images/03_fx.png)

上の段が STEREO DIGITAL DELAY、下の段が PLATE REVERB です。どちらもキャビネットのあとにかかります。

Delay・Delay Mode・Reverb は、EQ と CAB のページと同じ上下のレバーです。上が Off（Delay Mode では Mono）、下が On（Stereo）です。レバーの上半分か下半分を押すと切り替わります。

| 番号 | 名前 | 範囲 | 初期値 | 内容 |
|---|---|---|---|---|
| 22 | Delay | Off / On | Off | ディレイのオンとオフ |
| 23 | Delay Time | 20〜2000 ms | 380 ms | ディレイの時間。Stereo のときは左の時間です |
| 24 | Feedback | 0〜90 % | 30 % | 繰り返しの量。Stereo のときは左の量です |
| 26 | Delay Tone | 0〜10 | 5.0 | 繰り返しの明るさ |
| 32 | Delay Mode | Mono / Stereo | Stereo | Mono は 1 つのディレイ、Stereo は左と右で別のディレイです |
| 33 | Time R | 20〜2000 ms | 285 ms | Stereo のときの右の時間 |
| 34 | Feedback R | 0〜90 % | 30 % | Stereo のときの右の繰り返しの量 |
| 35 | Cross | 0〜100 % | 100 % | 0 % は左と右が別々に繰り返し、100 % は左と右を交互に行き来します（ピンポン） |
| 25 | Delay Mix | 0〜100 % | 30 % | ディレイの音量 |
| 27 | Reverb | Off / On | On | リバーブのオンとオフ |
| 28 | Rev PreDelay | 0〜500 ms | 30 ms | 弾いてからリバーブが始まるまでの時間 |
| 29 | Rev Decay | 0.5〜8 s | 2.5 s | 残響の長さ |
| 30 | Rev Tone | 0〜10 | 5.0 | 残響の明るさ |
| 31 | Rev Mix | 0〜10 | 0.0 | リバーブの量。AMP ページの Reverb と同じつまみです |

Reverb は最初から On ですが、Rev Mix が 0 なので、リバーブはかかっていません。Rev Mix を上げるとかかります。

ディレイとリバーブは、オフにすると処理を止めるので CPU を使わず、より軽く動きます。使わないときはオフにしておいてください。

### CAB ページは、入出力の音量とキャビネットを選ぶページです

![CAB ページ](images/04_cab.png)

上の段に Input Trim・Output、下の CABINET の段にフォルダ表示（Cab Folder）・キャビネット表示（Cab）・前と次のボタン（Cab Step）・Cab Mode があります。

| 番号 | 名前 | 範囲 | 初期値 | 内容 |
|---|---|---|---|---|
| 2 | Input Trim | −12〜+12 dB | 0 dB | アンプに入るレベル。上げるほど強く歪みます |
| 0 | Output | −40〜+6 dB | 0 dB | 出力レベル |
| 14 | Cab Folder | Built-in・My IRs・サブフォルダ・Off | Built-in | キャビネットのフォルダ切り替え |
| 11 | Cab | 内蔵 17 種類・ユーザー IR / Off | Modern UK 2 | キャビネットの IR |
| 15 | Cab Step | Prev / − / Next | − | キャビネットを 1 つ前・1 つ次へ送るボタン |
| 12 | Cab Mode | IR / Emulated | IR | IR の畳み込み、または軽いフィルターによるキャビネットの再現（Emulated）。上下のレバーで、上が IR、下が EMULATED。レバーの上半分か下半分を押して切り替えます |

### EQ ページは、キャビネットのあとのグラフィック EQ です

![EQ ページ](images/05_eq.png)

キャビネットのあとに置く 7 バンドのグラフィック EQ です。帯域の並びは Boss の GE-7 と同じです。低音を削る Low Cut と、高音を削る High Cut もこのページにあります。Low Cut と High Cut は EQ の一部で、EQ を On にしたときだけ効きます。EQ を Off にしているあいだは EQ の処理を止めるので、CPU を使いません。

| 番号 | 名前 | 範囲 | 初期値 | 内容 |
|---|---|---|---|---|
| 39 | EQ | Off / On | Off | グラフィック EQ のオンとオフ |
| 40 | Low Cut | 20〜300 Hz | 20 Hz | キャビネットのあとで低音を削ります（24 dB/oct）。20 Hz では削りません |
| 41〜47 | 100 Hz・200 Hz・400 Hz・800 Hz・1.6 kHz・3.2 kHz・6.4 kHz | −15〜+15 dB | 0 dB | それぞれの帯域を上げ下げします |
| 36 | High Cut | 2000〜20000 Hz | 20000 Hz | キャビネットのあとで高音を削ります（12 dB/oct）。20000 Hz では削りません |

### FOOTSW ページで、MIDI のフットスイッチからブースターをオンとオフにします

![FOOTSW ページ](images/06_footsw.png)

MPC のエフェクトには MIDI が届きません。そのため、プラグインが自分でコントロールチェンジ（CC）を受け取ることはできません。MPC の MIDI Learn を使うと、コントローラーから来た CC を、このページの Sw Boost に結び付けられます（おすすめの CC は 108 です）。

| 番号 | 名前 | 範囲 | 初期値 | 内容 |
|---|---|---|---|---|
| 38 | Sw Boost | Off / On | Off | 値が 64 以上のとき Boost を切り替えます。そのあと、スイッチは自分でオフに戻ります |

フットスイッチは、押したときに 127、離したときに 0 を送る形（モーメンタリー）にしてください。押すたびに 127 と 0 を交互に送る形（ラッチ）では、2 回に 1 回しか働きません。ラッチのスイッチは、Boost そのものに結び付けることもできます。本物のフットスイッチを MPC の MIDI Learn で結び付ける操作は、まだ確かめていません。

## キャビネット

Cab では、次の 17 種類のキャビネットと Off を選べます。

Modern UK 2・Modern US 2・Modern US 3・80s UK 2・80s US 2・Vintage UK 2・Vintage US 2・Speaker 2・Speaker 1・Modern UK 1・Modern US 1・Modern US 4・80s UK 1・80s US 1・Vintage UK 1・Vintage US 1・Radio

- 名前の末尾が「2」のものは中音と高音が比較的残り、「1」のものはより落ち着いた音になります
- どのキャビネットも低音が強めです。低音が多すぎるときは、Bass を下げる、EQ ページで EQ を On にして Low Cut を上げる、Cab Mode を Emulated にする、のいずれかを試してください
- 録音のときは、高音や低音が邪魔になることが多くあります。EQ ページで EQ を On にし、高音を削るときは High Cut を下げ、低音を削るときは Low Cut を上げてください
- キャビネットを切り替えたり、Off や Emulated にしたりしても、音量が大きく変わらないようにそろえてあります
- Cab Mode を Emulated にすると、IR を使わずに軽いフィルターでキャビネットの音を再現します。グラフィック EQ とは関係ありません。CPU の負荷を抑えたいときに使えます

### 自分のキャビネット IR を追加する

手持ちのキャビネット IR（WAV 形式、サンプリング周波数は自動変換、最初のチャンネルを使用。64 ビット浮動小数点の WAV は非対応）を、MPC のドライブの次のいずれかに置いてプラグインを読み込み直すと一覧に出ます。

- `VST2 Plugins/Presets/veltrea - VST - AMP Detonator/IR/`（プラグインを更新しても残ります）
- `VST2 Plugins/Cab IRs/`（veltrea のほかのアンププラグインと共通）
- プラグインの `Content/IR/User/`

ファイル数に上限はなく、選択した 1 つだけを読み込むため数が増えてもメモリと CPU の使用量は増えません。サブフォルダも 8 段まで自動で探し、CAB ページの **FOLDER** でフォルダを選び、**PREV / NEXT** ボタンで 1 つずつ切り替えられます（3 つの置き場所に直接置いたファイルは「My IRs」に入ります）。プロジェクトはキャビネットをファイル名で覚えるため、あとからファイルを追加・移動しても同じキャビネットで開けます。利用許諾のある IR ファイルのみを使用してください。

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

MPC Sample にはプラグインの画面が無いため、この 6 つ以外のパラメーターは初期の値のままになります。ブースターとディレイは Off、リバーブは Rev Mix が 0 なので、MPC Sample ではかかりません。

## 信号の流れ

Input Trim → ノイズゲート → ブースター（Boost が On のとき） → 真空管の歪み段（2 段か 3 段） → トーンスタック → パワー段（Sag） → Presence → キャビネット（IR / Emulated） → グラフィック EQ（EQ が On のとき。Low Cut・7 つの帯域・High Cut） → ディレイ → リバーブ → Output

キャビネットまではモノラルで処理します。左右の入力を混ぜて 1 つにします。ディレイとリバーブはステレオで、左と右に違う音を出します。ディレイとリバーブを使わないときは、左右に同じ音が出ます。

## 前の版で保存したプロジェクトは、音が少し変わります

EQ ページを足す前の版で保存したプロジェクトは、設定はそのまま開きます。ただし、次の 2 つの点で音が変わります。

- CAB ページにあった Low Cut を無くしました。この Low Cut は、アンプの前で低音を削っていました（初期値 80 Hz）。そのため、低音が前より少し増えます。低音を削りたいときは、EQ ページで EQ を On にして、そこの Low Cut を上げてください。こちらはキャビネットのあとで削ります
- High Cut はグラフィック EQ の一部になり、EQ が On のときだけ効きます。High Cut を下げて保存したプロジェクトは、EQ ページで EQ を On にすると、前と同じ高音になります

## アンインストール

`VST2 Plugins` の中の `veltrea - VST - AMP Detonator` フォルダを削除します。Detonator を使っていたプロジェクトは開けますが、Detonator の音はかからなくなります。

MPC が止まる、プラグインが一覧に表示されない、といったときも、このフォルダを削除して MPC を再起動してください。

以前の名前「HiGain Amp」や「AMP HiGain」のフォルダ（`veltrea - VST - HiGain Amp` など）が残っている場合、そのフォルダを使っていたプロジェクトは、Detonator には自動では切り替わりません。

## CPU 負荷と制限事項

- CPU の負荷を軽くしたいときは、Stages を 2 Stages にするか、Cab Mode を Emulated にしてください
- ブースター・ディレイ・リバーブは、Off にすると処理を止めるので CPU を使わず、より軽く動きます。使わないときは Off にしておいてください。リバーブは Rev Mix が 0 のあいだも動きません
- MPC One での CPU 負荷は、Detonator 単独で測定できしだいここに載せます
- データホイールでは値を変えられません。画面のタッチか Q-Link つまみを使ってください

## ライセンスとクレジット

Detonator は MIT ライセンスで公開しています。

- Detonator: MIT ライセンス（Copyright (c) 2026 veltrea）
- ソースコード: https://github.com/veltrea/amp-detonator
- ブースターの 5 種類のペダル、ディレイ、リバーブは、veltrea のほかのプラグイン（Green Nine・Orange DS・Mustard Dist・Acid Line・AMP Quad Stack・Obsidian Stack・AMP Brown Hot Rod）から写したものです。どれも MIT ライセンスです

Detonator は、以下のオープンソースソフトウェアとデータを使って制作しています。

- [ToobAmp](https://github.com/rerdavies/ToobAmp): MIT ライセンス（Copyright (c) 2020-2023 Robin E. R. Davies）。歪み段、トーンスタック、ノイズゲート、オーバーサンプリングのフィルター
- [FFTConvolver](https://github.com/HiFi-LoFi/FFTConvolver): MIT ライセンス（Copyright (c) 2017 HiFi-LoFi）。キャビネットの畳み込み。大浦拓哉さんの FFT を含みます
- キャビネットの IR 17 種類: Kristoffer Ekstrand（Adventure Kid Research & Technology）さん、[CC-BY-4.0](https://creativecommons.org/licenses/by/4.0/)
- MPC Plugin SDK のフレームワーク: MIT ライセンス（Copyright (c) inMusic Brands）

「JCM800」「Marshall」「Bassman」「Fender」「Tube Screamer」「TS9」「Ibanez」「BOSS」「DS-1」「MXR」「Distortion+」「RAT」「ProCo」「Xotic」「EP Booster」「Echoplex」は、それぞれの持ち主の商標です。元になった回路の種類を示すためにだけ使っています。Detonator は、これらの会社とは関係がありません。
