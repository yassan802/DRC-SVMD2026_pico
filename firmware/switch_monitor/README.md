# SW0～SW3 入力テスト

DRC-SVMD2026_picoの常開スイッチ4入力を、Arduino IDEのシリアルモニタで確認する専用スケッチです。押したときと離したときにスイッチ名と状態を表示します。追加ライブラリは不要です。

## 入力の対応

| スイッチ入力 | RP2354AのGPIO |
| --- | --- |
| SW0 | GPIO17 |
| SW1 | GPIO16 |
| SW2 | GPIO13 |
| SW3 | GPIO12 |

`INPUT_PULLUP`で内部プルアップを有効にします。スイッチが開いているとHIGH、押してGNDと短絡するとLOWになります。入力が30ms連続して同じ状態になった時点で変化を確定するため、チャタリングによる表示の重複を抑えられます。複数のスイッチを同時に押した場合も、それぞれ表示します。

## Arduino IDEで書き込む

1. LED点滅テストと同じEarle F. Philhower氏の「Raspberry Pi Pico/RP2040/RP2350」コアを使用します。未導入の場合、追加のボードマネージャURLは次のとおりです。

   ```text
   https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
   ```

2. このフォルダの `switch_monitor.ino` を開き、以下を選びます。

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
5. 書き込み後に現れる基板のCOMポートを選び、「ツール → シリアルモニタ」を開きます。速度は **115200bps** に設定します。文字を送信する操作は不要です。

シリアルモニタを開いた時点で4入力の現在の状態を表示します。閉じてから再度開いた場合にも表示します。未接続中もスイッチ入力の監視を続けます。

## 表示例

何も押さずにシリアルモニタを開くと、次のように表示します。

```text
SW0-SW3 input test (30 ms debounce)
PRESSED = switch closed; RELEASED = switch open
SW0: RELEASED
SW1: RELEASED
SW2: RELEASED
SW3: RELEASED
```

SW2を押してから離すと、次の2行が追加されます。

```text
SW2: PRESSED
SW2: RELEASED
```

各スイッチを1個ずつ押して離し、対応するスイッチ名で `PRESSED`（押された）と `RELEASED`（離された）が表示されることを確認してください。

## ビルド済みファームウェアを使う

同梱の `switch_monitor.uf2` をBOOTモードのUSBドライブへコピーする方法でも書き込めます。書き込み後はArduino IDEで基板のCOMポートを選び、シリアルモニタを開いてください。

## 検証

Arduino CLI 1.5.1、Arduino-Pico 6.2.0で、上記のボード設定によるコンパイル成功を確認しました。プログラム容量は52,084バイト、RAM使用量は9,720バイトです。実機への書き込み・動作確認は未実施です。
