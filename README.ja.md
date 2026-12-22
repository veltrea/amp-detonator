**他の言語で読む:** [English](README.md)

# Detonator

Akai MPC のスタンドアロン機と MPC Sample で動く、ハイゲインのギターアンプシミュレーターです。MPC 本体の Amp Sim では出しにくい、強く歪んだギターの音を作れます。

Robin E. R. Davies さんの [ToobAmp](https://github.com/rerdavies/ToobAmp)（MIT ライセンス）をベースにしています。ToobAmp に含まれる真空管の歪み段・トーンスタック（JCM800 / Bassman / Baxandall）・ノイズゲート・17 種類の内蔵キャビネット IR を使い、パワー段の sag やユーザー自身の WAV 形式 IR 読み込みと合わせています。

さらに、アンプの前に置くブースター（TS9・DS-1・Dist+・RAT・Eb の 5 種類。Eb は EP ブースターを元にしたクリーンブースターです）と、キャビネットのあとに置く 7 バンドのグラフィック EQ（Low Cut と High Cut つき）・ステレオのディレイ・プレートリバーブを入れました。画面は AMP・BOOST・FX・CAB・EQ・FOOTSW の 6 ページです。

MPC のプラグインの一覧とフォルダでは、アンプのプラグインをまとめて並べるために、先頭に「AMP」を付けた「AMP Detonator」（フォルダ名 `veltrea - VST - AMP Detonator`）と表示されます。

- [紹介ページとマニュアル](https://veltrea.github.io/amp-detonator/index.ja.html)

## スクリーンショット

![AMP ページ](docs/manual/images/01_amp.png)

![BOOST ページ](docs/manual/images/02_boost.png)

![FX ページ](docs/manual/images/03_fx.png)

![CAB ページ](docs/manual/images/04_cab.png)

## 動作環境

- MPC OS 3.10.1 以降が必要です。あわせて外部プラグインを有効にしてください: Preferences → Enhancements (Beta) → Enable Enhancements and External Plugin Support。
- MPC Sample では、Knob FX として使えます（ファームウェア 1.4.0 以降。MIDI Config → Dev Enhancements (Beta) → Custom Plug-In Support）。

**サポート・お問い合わせについて：** Detonator は非公式のサードパーティ製プラグインであり、Akai（inMusic）および ToobAmp の作者とは関係ありません。不具合や使い方について Akai のサポートや ToobAmp の作者へ問い合わせないでください。また、プラグインの不具合で MPC が止まることもあるため、プロジェクトはこまめに保存してください。

## 特長

- **ハイゲインの歪み:** 真空管の歪み段を 2 段か 3 段重ねて、クランチからハイゲインのリードまで作れます。
- **3 種類のトーンスタック:** ToobAmp に含まれる JCM800・Bassman・Baxandall の 3 回路を切り替えられます。
- **パワー段の sag:** 強く弾いたときに音が少し詰まる、真空管アンプらしい反応を出せます。
- **内蔵 17 種類 + ユーザー IR 対応:** 内蔵の 17 種類に加えて、自分の WAV 形式のキャビネット IR も読み込めます。軽い EQ でキャビネットを再現するモードもあります。
- **音量のそろったキャビネット:** キャビネットを切り替えたり、キャビネットを Off や Emulated にしたりしても、音量が大きく変わらないようにそろえてあります。
- **ノイズゲート:** ハイゲインで出やすいノイズを、アンプに入る前に抑えられます。
- **5 種類のブースター:** TS9・DS-1・Dist+・RAT・Eb の回路をシミュレーションしたペダルを、アンプの前に 1 台つなげます。Eb は EP ブースターを元にしたクリーンブースターです。Drive は本物の 1 つだけのつまみに当たり、音を約 +4 dB から +16 dB まで大きくします。Tone は本物の Bright スイッチをつまみにしたもので、0 が Bright を切った音、10 が入れた音です。
- **ステレオのディレイとプレートリバーブ:** キャビネットのあとにかかります。ディレイは左と右で別の時間にでき、ピンポンにもできます。
- **グラフィック EQ:** キャビネットのあとに、7 バンドのグラフィック EQ と Low Cut・High Cut があります。録音のときに邪魔になることが多い高音と低音を削るために付けました。EQ を On にしたときだけ効きます。

## 画面の構成

画面は 6 ページあり、画面下のボタンで切り替えます。

- **AMP:** アンプヘッドの前面を模したページです。Gain・Bass・Middle・Treble・Presence・Sag・Gate・Reverb のつまみと、ブースターのオンとオフ・Stages・Stack を切り替える上下のレバーがあります。
- **BOOST:** アンプの前に置くペダルのページです。ペダルの種類（TS9・DS-1・Dist+・RAT・Eb）と、Drive・Tone・Level があります。画面には、選んだペダルの絵が出ます（画面では DS-1 を D3-1 と表示します）。
- **FX:** ステレオのディレイとプレートリバーブのページです。
- **CAB:** Input Trim・Output と、キャビネットを選ぶ欄（フォルダ・キャビネット・前と次のボタン・Cab Mode）があります。
- **EQ:** キャビネットのあとに置くグラフィック EQ のページです。EQ のオンとオフ、Low Cut、7 つの帯域（100 Hz から 6.4 kHz。Boss の GE-7 と同じ並び）、High Cut があります。
- **FOOTSW:** MIDI のフットスイッチで使う Sw Boost のスイッチがあります（下の節を読んでください）。

## 信号の流れ

Input Trim → ノイズゲート → ブースター（Boost が On のとき） → 真空管の歪み段（2 段か 3 段） → トーンスタック → パワー段（Sag） → Presence → キャビネット（IR / Emulated） → グラフィック EQ（EQ が On のとき。Low Cut・7 つの帯域・High Cut） → ディレイ → リバーブ → Output

キャビネットまではモノラルで処理します。ディレイとリバーブはステレオです。

## パラメーター

パラメーターの番号・範囲・初期値は、[マニュアル](docs/manual/MANUAL.ja.md)のページごとの表に載っています。

内蔵の 17 種類の IR は Kristoffer Ekstrand（Adventure Kid）さんのもので、名前の末尾が「2」のものは中音と高音が比較的残り、「1」のものはより落ち着いた音になります。低音が多すぎるときは、Bass を下げる、EQ を On にして Low Cut を上げる、Cab Mode を Emulated にする、のいずれかを試してください。

自分のキャビネット IR（WAV 形式、最初のチャンネルを使用、64 ビット浮動小数点は非対応）は、MPC のドライブの次のいずれかに置いてプラグインを読み込み直すと一覧に出ます。サブフォルダ（8 段まで）やファイル数無制限に対応し、選択した 1 つだけを読み込むため数が増えてもメモリと CPU 負荷は増えません。曲にはファイル名で保存されます。

- `VST2 Plugins/Presets/veltrea - VST - AMP Detonator/IR/`（プラグインを更新しても残ります）
- `VST2 Plugins/Cab IRs/`（veltrea のほかのアンププラグインと共通）
- プラグインの `Content/IR/User/`

## MIDI のフットスイッチでブースターをオンとオフにする

MPC のエフェクトには MIDI が届きません。そのため、プラグインが自分でコントロールチェンジ（CC）を受け取ることはできません。
MPC の MIDI Learn を使うと、コントローラーから来た CC をプラグインのパラメーターに結び付けられます。
そのためのスイッチを FOOTSW のページに置いています。

おすすめの CC 番号は次のとおりです。102 から 119 は MIDI の規格で用途が決まっていない番号です。veltrea のプラグインはどれも同じ番号を使います。

| スイッチ | 働き | おすすめの CC |
|----------|------|---------------|
| Sw Boost | ブースターのオンとオフを切り替える | 108 |

値が 64 以上のとき、スイッチが押されたことになります。押したあと、スイッチは自分でオフに戻ります。64 より小さい値では何も起きません。
フットスイッチは、押したときに 127、離したときに 0 を送る形（モーメンタリー）にしてください。
押すたびに 127 と 0 を交互に送る形（ラッチ）では、2 回に 1 回しか働きません。ラッチのスイッチは、Sw Boost ではなく Boost そのものに結び付けることもできます。

本物のフットスイッチの CC を、MPC の MIDI Learn でこのプラグインに結び付ける操作は、まだ確かめていません。

## MPC Sample での使い方

MPC Sample では、Detonator は Knob FX として使います。本体の 3 つのつまみで Gain・Treble・Output を、SHIFT を押しながら Gate・Bass・Cab を操作できます。MPC Sample にはプラグインの画面が無いため、ほかのパラメーターは初期の値のままになります。ブースター・ディレイ・リバーブはかかりません。

## CPU 負荷

CPU の負荷を軽くしたいときは、Stages を 2 Stages にするか、Cab Mode を Emulated にしてください。ブースター・ディレイ・リバーブは、使わないときは Off にしてください。MPC One での CPU 負荷は、単独で測定できしだいここに載せます。

## ライセンスとクレジット

Detonator は MIT ライセンスで公開しています。詳しくは `LICENSE` を参照してください。

- Detonator: MIT ライセンス（Copyright (c) 2026 veltrea）
- ソースコード: https://github.com/veltrea/amp-detonator
- ブースターの 5 種類のペダル、ディレイ、リバーブは、veltrea のほかのプラグイン（Green Nine・Orange DS・Mustard Dist・Acid Line・AMP Quad Stack・Obsidian Stack・AMP Brown Hot Rod）から写したものです。どれも MIT ライセンスです

Detonator は、以下のオープンソースソフトウェアとデータを使って制作しています。詳しくは `THIRD_PARTY_LICENSES.md` を参照してください。

- [ToobAmp](https://github.com/rerdavies/ToobAmp): MIT ライセンス（Copyright (c) 2020-2023 Robin E. R. Davies）。歪み段、トーンスタック、ノイズゲート、オーバーサンプリングのフィルター
- [FFTConvolver](https://github.com/HiFi-LoFi/FFTConvolver): MIT ライセンス（Copyright (c) 2017 HiFi-LoFi）。キャビネットの畳み込み。大浦拓哉さんの FFT を含みます
- キャビネットの IR 17 種類: Kristoffer Ekstrand（Adventure Kid Research & Technology）さん、CC-BY-4.0
- MPC Plugin SDK のフレームワーク: MIT ライセンス（Copyright (c) inMusic Brands）

「JCM800」「Marshall」「Bassman」「Fender」「Tube Screamer」「TS9」「Ibanez」「BOSS」「DS-1」「MXR」「Distortion+」「RAT」「ProCo」「Xotic」「EP Booster」「Echoplex」は、それぞれの持ち主の商標です。元になった回路の種類を示すためにだけ使っています。Detonator は、これらの会社とは関係がありません。

## ソース構成

- `src/HiGainAmp.cpp`: MPC 用プラグイン本体
- `src/third_party/toobamp/`: ToobAmp のソースコード
- `src/third_party/fftconvolver/`: FFTConvolver のソースコード
- `src/TubeScreamer.h`・`src/DS1.h`・`src/DistPlus.h`・`src/RatDSP.h`・`src/EpBoost.h`: ブースターのペダル
- `src/StereoDelay.h`・`src/PlateReverb.h`: ディレイとリバーブ
- `Content/cab/`: キャビネットの IR
- `art/`: 画面の絵を描画するスクリプト
- `ui.json`: 画面の配置
