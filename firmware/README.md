# DRC-SVMD2026_pico テストプログラム

機能を1つずつ確認するため、[GPIO0のLED点滅](led_blink/README.md)、[SW0～SW3の入力表示](switch_monitor/README.md)、[SV0～SV5の同時サーボ動作](servo_all_sweep/README.md)、[UNO R4からの標準・拡張CAN受信](can_receive/README.md) の専用スケッチを用意しています。LED・スイッチ・サーボの試験には追加ライブラリは不要です。CAN受信にはACAN2040を使用します。

現在のCAN単独テストは、[UNO R4送信側](uno_r4_can_sender/README.md)と組み合わせます。UNO側ではArduino UNO R4 Boards 1.6.0に付属するArduino_CANを使用します。CAN端子はMinimaがTX=D4／RX=D5、WiFiがTX=D10／RX=D13で、UNO側ATA6561のVIOには5Vを使います。具体的な配線と表示例は[CAN受信の説明](can_receive/README.md)を参照してください。

以下の総合テスト版は、RP2354A、6chサーボ、常開リミットスイッチ4入力、LED、ESP32とのCAN通信をまとめて確認するための参考として残しています。リミットスイッチは入力表示だけに使用します。

## ファイル

| ファイル | 用途 |
| --- | --- |
| `led_blink/led_blink.ino` | 最初の試験: GPIO0のD3を点滅させるスケッチ |
| `switch_monitor/switch_monitor.ino` | SW0～SW3の押下・解放をシリアルモニタに表示するスケッチ |
| `servo_all_sweep/servo_all_sweep.ino` | SV0～SV5を同時に0°→45°→90°→135°→180°へ動かすスケッチ |
| `can_receive/can_receive.ino` | UNO R4から標準ID 0x12 / hello・拡張ID 0xABCDEF / worldを受信し、一致回数を表示するスケッチ |
| `uno_r4_can_sender/uno_r4_can_sender.ino` | Arduino_CANを使用するUNO R4 Minima／WiFi用の送信スケッチ |
| `rp2354_board_test/rp2354_board_test.ino` | 総合テスト版（参考） |
| `rp2354_board_test/board_config.h` | GPIO、パルス幅、CAN設定 |
| `esp32_twai_test/esp32_twai_test.ino` | 総合テスト版の通信相手となる従来のESP32用スケッチ |

ESP32用は提供されたコードのTX=GPIO16、RX=GPIO4、500kbps、標準ID `0x123`、データ `hello` を維持しています。先頭の壊れた `#include` を修正し、返信受信、送信成功通知、エラー表示を追加しました。OneDriveにある元ファイルは変更していません。

## Arduino IDEの設定

1. 「ファイル → 基本設定 → 追加のボードマネージャのURL」に次を追加します。

   ```text
   https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
   ```

2. ボードマネージャからEarle F. Philhower氏の **Raspberry Pi Pico/RP2040/RP2350** をインストールします。検証対象のバージョンは **6.2.0** です。
3. CAN用ライブラリ **ACAN2040 1.0.6** を追加します。[検証対象のソースZIP](https://github.com/obdevel/ACAN2040/archive/502076968968f729bcf37fc649854edbbb15979c.zip)をダウンロードし、「スケッチ → ライブラリをインクルード → .ZIP形式のライブラリをインストール」から追加します。
4. `rp2354_board_test/rp2354_board_test.ino` を開き、次の設定を選びます。隣にある `board_config.h` も同じフォルダに置いてください。

| 項目 | 選択 |
| --- | --- |
| Board | Generic RP2350 |
| Chip Variant | RP2350A |
| Flash Size | 2MB (no FS) |
| CPU Speed | 150 MHz |
| CPU Architecture | ARM |
| Optimize | Small (-Os) (standard) |
| Operating System | None |
| USB Stack | Pico SDK |
| PSRAM CS / Size | None / 0MByte |
| Upload Method | Default (UF2) |

RP2354AはRP2350Aと同じピン配置で、パッケージ内に2MBのフラッシュがあります。IDEにRP2354Aという選択肢がなくても、この設定で使用できます。Arduino Mbed系のコアではなく、上記のArduino-Picoコアを使います。

最初の書き込みでは、USB接続した状態でBOOTを押しながらRESETを押して離し、その後BOOTを離します。「ポート」のUF2 Boardから書き込みます。書き込み後は現れたCOMポートを選びます。BOOTを押しながらUSB接続する方法も使えます。シリアルモニタは115200bps、改行ありに設定します。

ESP32側は `esp32_twai_test/esp32_twai_test.ino` を別のIDEウィンドウで開き、実物に合うESP32ボードとポートを選んでください。従来のESP32向けGPIO16/4を使用しています。PSRAM等でこれらの端子を使用するボードでは、実物の端子仕様を確認し、必要なら先頭の定数を変更します。

## 電源と配線

### 制御側とサーボ側

- 制御側はUSB、またはJ7/J8の4番から安定した5Vを給電します。USB側には逆流防止ダイオードがあります。
- サーボ側はJ9に別途5Vを給電します。J9は1番=GNDPWR、2番=+5VPです。USBだけではサーボ側へ給電されません。
- J11/J12/J18/J19/J20/J21は、1番=GNDPWR、2番=+5VP、3番=信号です。SG90は通常、茶=GND、赤=電源、橙=信号です。ケーブル実物とコネクタ番号を確認してください。
- 制御側GNDとサーボ側GNDPWRは回路上で分離されています。CANの基準GNDには制御側GNDを使用します。
- 実装するフォトカプラーはTLP2348（回路図表記はTLP2361）です。今回のSG90試験では、サーボ側J9へ安定した5Vを給電します。別機種への変更時は、サーボと基板部品の定格に合わせて電源を選んでください。
- 初回はサーボ1個から確認します。6個やDS3218を使うときは、接続するサーボの負荷・始動電流に対応した電源を用意します。

スケッチは起動時にサーボGPIOをLOWにします。電源投入から初期化までの信号状態や、パルス停止後にサーボが保持力を解除するかはソフトだけでは保証できません。`stop` はPWM停止であり、電源遮断ではありません。

### CAN (ESP32側もATA6561)

| 接続 | 配線 |
| --- | --- |
| ESP32 GPIO16 | ESP32側ATA6561 TXD (1番) |
| ESP32 GPIO4 | ESP32側ATA6561 RXD (4番) |
| ESP32側ATA6561 VDD (3番) | 安定した5V |
| ESP32側ATA6561 VIO (5番) | ESP32の3.3V |
| ESP32側ATA6561 VSS (2番) / STBY (8番) | ESP32側GND |
| ESP32側ATA6561 CANL (6番) | 基板J7/J8の2番 CAN_L |
| ESP32側ATA6561 CANH (7番) | 基板J7/J8の3番 CAN_H |
| ESP32側GND | 基板J7/J8の1番 GND |

ATA6561のVDDには5V、VIOには3.3Vを使います。STBYはLOWで通常通信にします。VDD・VIOそれぞれに0.1µFのデカップリングを近接配置します。ESP32のGPIOへ5Vロジックを出す設定にしないでください。

2台だけの短い試験バスでは、両端に120Ωずつ終端を入れます。本基板側はJP2を閉じます。ESP32側はモジュール等の終端抵抗の有無を確認し、重複しないようにします。電源OFFでCAN_HとCAN_Lの間を測った場合の目安は約60Ωです。J7/J8は同じCANバスの並列端子です。

本試験はClassical CAN、500kbps、11bit標準ID、5byteのデータフレームを使います。

## GPIO

| 機能 | GPIO | 基板端子 |
| --- | --- | --- |
| SV0 | 11 | J11 |
| SV1 | 10 | J12 |
| SV2 | 9 | J18 |
| SV3 | 3 | J19 |
| SV4 | 2 | J20 |
| SV5 | 1 | J21 |
| SW0 | 17 | SW_0 |
| SW1 | 16 | SW_1 |
| SW2 | 13 | SW_2 |
| SW3 | 12 | SW_3 |
| LED | 0 | D3 |
| CAN RX / TX | 19 / 20 | U2 RXD / TXD |

番号はGPIO番号であり、QFNパッケージの物理ピン番号ではありません。サーボはハードウェアPWMを使い、CANはPIO0を使います。Servoライブラリは不要です。GP10/11とGP2/3はPWMスライスを共有しますが、A/Bの別チャンネルなので、同じ50Hz周期で独立したパルス幅を出せます。CANの割り込み内ではシリアル出力をせず、受信イベントをメインループで処理します。

## コマンド

起動直後は全サーボのPWM停止、D3は点滅、スイッチは内部プルアップ入力、CANは通信開始となります。USBシリアルが接続されるとヘルプと状態を表示します。

| コマンド | 動作 |
| --- | --- |
| `help` | コマンド一覧 |
| `status` | サーボ、スイッチ、クロック、CANカウンタを表示 |
| `led on` / `led off` / `led auto` | D3の点灯・消灯・点滅 |
| `servo 0 1450` | SV0に1450µsのパルスを継続出力 |
| `center 0` | SV0を中央パルスへ |
| `center all` | 全6chを中央パルスへ |
| `sweep 0` | SV0を1450 → 1200 → 1700 → 1450µs、各700msで一度試験し、PWM停止 |
| `test` | 上記をSV0からSV5まで1chずつ実行し、PWM停止。約16.8秒 |
| `stop` / `stop all` | 試験シーケンスを中止し、全ch PWM停止 |
| `stop 0` | 試験シーケンスがあれば中止し、SV0のPWM停止 |
| `can` | 標準ID 0x321、データ `pico!` を送信 |

サーボの周期は20ms (50Hz)、手動指令の許容範囲は1000～2000µsです。秋月のSG90資料では中央が1.45msとなっているため、中央パルスは1450µsにしています。試験は中央付近の1200～1700µsに限定しています。表示はパルス幅であり、角度や実際の到達位置の測定結果ではありません。

SG90の資料に記載された約0.5～2.4msの全域は初期テストでは使用しません。DS3218等へ変更する際は、実物の仕様と機械的な可動域を確認して `board_config.h` の中央・上下限・試験パルスを変更します。PWM周期はこの版では50Hzで統一しています。

SW0～SW3は20msのチャタリング対策後、変化時に `PRESSED` / `OPEN` を表示します。押下=LOWです。押してもサーボ出力を止めません。

## 確認の順番と合格条件

1. サーボを接続せず制御側へ給電し、D7 (+5V)、D8 (+3.3V)、D3の点滅、シリアルの起動表示を確認します。電源を測れる場合は3.3Vとコア電源1.1Vも確認します。
2. `led on` / `led off` / `led auto` を送り、D3だけが対応することを確認します。
3. 常開スイッチをSW_0～SW_3へ接続し、押下で対応番号が `PRESSED`、離すと `OPEN` に変わることを確認します。スイッチを取り付ける前に端子を短絡して確認することもできます。
4. CANを配線し、ESP32のスケッチを動かします。基板側で毎秒 `CAN RX id=0x123 STD dlc=5 data=68 65 6C 6C 6F` が出て、`hello` カウンタが増えることを確認します。
5. 基板側から `0x321 / hello` が返り、基板側の `CAN TX CONFIRMED`、ESP32側の `CAN TX SUCCESS` と `RP2354A hello reply verified.` を確認します。`QUEUED` は送信予約であり、送信成功の証拠ではありません。
6. さらに基板側で `can` を送り、ESP32に `0x321 / 70 69 63 6F 21` が届くことを確認します。これで双方向のデータ送受信を確認できます。
7. J9へサーボ用5Vを給電し、SV0にSG90を1個接続して `center 0`、`sweep 0`、`stop` を順に試します。最初は負荷を外して動作・異音を確認します。
8. SV1～SV5も各chを試します。6個を接続して試す場合は `test` で順番に動くことを確認します。同時にCAN受信とスイッチ表示が続くことも確認します。

CANのエラーカウンタが繰り返し増える場合は、CANH/CANLの取り違え、終端、制御側GND、両側ATA6561の5V/3.3V、STBY、ビットレートを確認します。基板側はUSBダイオード後のATA6561 VDDが推奨範囲4.5～5.5Vに入っているかも測定してください。

サーボの動作・角度を自動判定するフィードバック回路はありません。サーボの合格判定は目視、必要ならオシロスコープ等での20ms周期とパルス幅の測定で行います。

CANの送信成功通知については、[ESP-IDF 5.5のTWAIドライバ資料](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/api-reference/peripherals/twai.html)も参照できます。

## 検証記録

2026-10-04、Arduino CLI 1.5.1で両スケッチのコンパイルとリンクが成功しました。

| 対象 | 環境 | フラッシュ使用量 | RAM使用量 |
| --- | --- | --- | --- |
| RP2354A | Arduino-Pico 6.2.0、ACAN2040 1.0.6、Generic RP2350 / RP2350A / ARM / 150MHz / 2MB no FS | 60,224 byte | 11,008 byte |
| ESP32 | Arduino-ESP32 3.3.11、ESP32 Dev Module | 277,124 byte | 22,140 byte |

ACAN2040の確認対象コミットは `502076968968f729bcf37fc649854edbbb15979c` です。RP2354A側ではCANライブラリとSDKのレジスタ定義の再定義等の警告が出ますが、ビルドは成功しています。スケッチ自身の警告は修正済みです。ESP32側のビルド警告はありません。

このPCのArduino IDEにもArduino-Pico 6.2.0とACAN2040 1.0.6を導入しました。追加のボードマネージャURLを登録し、ACAN2040はIDEのスケッチブック内の `libraries` に配置しています。IDE同梱のArduino CLI 1.2.0と実際のIDE設定を使い、LED点滅、スイッチ入力、6chサーボ、CAN受信の4つの専用スケッチがコンパイルできることを確認しました。CAN受信は `Optimize More (-O2)`、それ以外は `Small (-Os)` を使用しています。ESP32用パッケージ3.3.11は既存のものを使用します。IDEを再起動してから、各専用スケッチのREADMEに従ってボードとポートを選んでください。

2026-10-13、CAN受信の専用スケッチをUNO R4からの標準ID 0x12 / helloと拡張ID 0xABCDEF / worldに対応させ、UF2も更新しました。Arduino IDE同梱CLI 1.2.0でRP2354A受信側、およびUNO R4 Minima・WiFi送信側の3設定のコンパイル成功を確認しました。UNO送信側にはCANイベントの診断表示も追加し、両UNO設定で再コンパイル成功を確認しました。

2026-10-13、このPCからCAN単独試験のRP2354A受信側とUNO R4 Minima送信側へ書き込み、標準・拡張CANフレームの受信を確認しました。終端は片側のみ120Ωという条件で、解析エラーが1回増え、その後45秒では増えていません。詳細は[実機調査記録](can_receive/hardware_test_2026-10-13.md)を参照してください。こちらからのPWM波形測定・サーボ動作・総合テスト版の実機検証は未実施です。

## 参照

- [Arduino-Picoのインストール手順](https://arduino-pico.readthedocs.io/en/latest/install.html)
- [Arduino-Pico開発者によるRP2354の設定説明](https://github.com/earlephilhower/arduino-pico/discussions/3427)
- [ACAN2040](https://github.com/obdevel/ACAN2040)
- [秋月電子 SG90](https://akizukidenshi.com/catalog/g/g108761/)
- [SG90データシート](https://akizukidenshi.com/goodsaffix/SG90_a.pdf)
- [TLP2361データシート](https://toshiba-semicon-storage.com/info/TLP2361_datasheet_en_20260309.pdf?did=14229&prodName=TLP2361)
- [ATA6561データシート](https://ww1.microchip.com/downloads/en/DeviceDoc/ATA6560-ATA6561-High-Speed-CAN-Transceiver-DS20005991A.pdf)
