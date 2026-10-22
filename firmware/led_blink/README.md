# GPIO0 LED点滅テスト

DRC-SVMD2026_picoのRP2354Aに接続されたD3を、500ms点灯・500ms消灯の1秒周期で点滅させます。GPIO0だけを操作するスケッチです。追加ライブラリとシリアルモニタは不要です。

## Arduino IDEで書き込む

1. Earle F. Philhower氏の「Raspberry Pi Pico/RP2040/RP2350」コアをインストールします。追加のボードマネージャURLは次のとおりです。

   ```text
   https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
   ```

2. このフォルダの `led_blink.ino` を開き、以下を選びます。

   | 項目 | 選択 |
   | --- | --- |
   | Board | Generic RP2350 |
   | Chip Variant | RP2350A |
   | Flash Size | 2MB (no FS) |
   | CPU Speed | 150 MHz |
   | CPU Architecture | ARM |
   | USB Stack | Pico SDK |
   | Upload Method | Default (UF2) |

3. 基板をUSB接続し、BOOTを押したままRESETを押して離し、その後BOOTを離します。BOOTを押しながらUSB接続する方法も使えます。
4. ポートで「UF2 Board」を選び、書き込みます。

RP2354Aは2MBフラッシュを搭載したRP2350A互換品なので、上記のボード設定を使用します。LED点滅試験には制御側のUSB給電だけで足ります。

## ビルド済みファームウェアを使う

同梱の `led_blink.uf2` は上記設定でビルドしたファームウェアです。BOOTモードで現れるUSBドライブへコピーすると、基板が再起動して点滅を開始します。Arduino IDEでコンパイルせずに試験できます。

## 合格条件

D3だけが500ms点灯・500ms消灯を繰り返せば、GPIO0とLED回路の基本動作を確認できます。D7（+5V）、D8（+3.3V）は電源表示LEDなので点灯したままです。

点滅周期を変えるときは `BLINK_INTERVAL_MS` を変更して再コンパイルしてください。

## 検証

Arduino CLI 1.5.1、Arduino-Pico 6.2.0で、上記のボード設定によるコンパイル成功を確認しました。プログラム容量は51,660バイト、RAM使用量は9,672バイトです。実機への書き込み・動作確認は未実施です。
