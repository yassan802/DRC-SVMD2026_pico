# UNO R4からのCAN受信テスト

DRC-SVMD2026_picoのRP2354Aで、Arduino UNO R4 Minima／WiFiから届く標準・拡張CANフレームを受信し、Arduino IDEのシリアルモニタに表示する専用スケッチです。

## 通信条件

| 項目 | 設定 |
| --- | --- |
| CAN方式 | Classical CAN |
| ビットレート | 500kbps |
| 標準フレーム | 11bit ID `0x12`、DLC=5、ASCII `hello`（HEX `68 65 6C 6C 6F`） |
| 拡張フレーム | 29bit ID `0xABCDEF`、DLC=5、ASCII `world`（HEX `77 6F 72 6C 64`） |
| 送信順序 | `hello` → 1秒待機 → `world` → 1秒待機 → 繰り返し |
| RP2354AのCAN RX / TX | GPIO19 / GPIO20 |
| CAN処理 | PIO0、ACAN2040 |
| シリアルモニタ | 115200bps |

CAN ID、標準／拡張フレーム、DLC、データのHEX・ASCIIを表示します。ID・フレーム種別・5バイトの内容が一致したとき、`STD hello OK` または `EXT world OK` と一致回数を表示します。リモートフレームは一致として数えません。他のIDや内容も表示するので、予期しない送信内容も確認できます。

`0x012` は `0x12` と同じID、`0x00ABCDEF` は `0xABCDEF` と同じIDです。それぞれ3桁・8桁で表示します。各データの送信間隔は約2秒で、標準と拡張が約1秒ごとに交互に届きます。

正常な受信フレームにはCANのACKを返します。アプリケーションの返信データは送信しません。[can2040 API](https://github.com/KevinOConnor/can2040/blob/master/docs/API.md#can2040_start)の通常動作を使用します。

## 電源とCAN配線

RP2354A基板とUNO R4をそれぞれUSBで給電し、CAN_H・CAN_L・制御側GNDの3本を接続します。サーボ電源J9への給電は、このCAN試験には不要です。

UNO R4側にもATA6561などの外付けCANトランシーバが必要です。ATA6561を使う場合の配線は以下のとおりです。

| UNO R4側ATA6561 | UNO R4 Minima | UNO R4 WiFi |
| --- | --- | --- |
| TXD（1番） | D4 | D10 |
| RXD（4番） | D5 | D13 |
| VSS（2番） | GND | GND |
| VDD（3番） | 5V | 5V |
| VIO（5番） | **5V** | **5V** |
| STBY（8番） | GND | GND |

CAN端子は両機種で異なります。導入済みのArduino UNO R4 Boards 1.6.0の[Minimaの端子定義](https://github.com/arduino/ArduinoCore-renesas/blob/1.6.0/variants/MINIMA/pins_arduino.h)と[WiFiの端子定義](https://github.com/arduino/ArduinoCore-renesas/blob/1.6.0/variants/UNOWIFIR4/pins_arduino.h)を確認しています。保存した送信スケッチは、選択されたボードの実際のCAN端子を起動時にも表示します。

UNO R4のRA4M1側GPIOは5Vのため、UNO側ATA6561のVIOには5Vを使います。以前のESP32接続ではVIO=3.3Vでしたが、UNO R4へ変更するときはここも合わせて変更します。RP2354A基板側のATA6561は回路どおりVIO=3.3Vです。VIOを接続先マイコンのI/O電源へ合わせることは[MicrochipのATA6561資料](https://ww1.microchip.com/downloads/en/DeviceDoc/atmel-9310-ata6560-ek-ata6561-ek_application-note.pdf)で説明されています。

VDD・VIOにはそれぞれ0.1µFのデカップリングを近接配置します。RP2354A基板側ATA6561のSTBYはGNDへ接続済みです。

| RP2354A基板のJ7またはJ8 | UNO R4側ATA6561 |
| --- | --- |
| 1番 GND | VSS（2番）／UNO側GND |
| 2番 CAN_L | CANL（6番） |
| 3番 CAN_H | CANH（7番） |

J7/J8は同じCANバスの並列端子です。各基板をUSBで給電する試験では、J7/J8の4番（+5V）をUNOへ接続する必要はありません。

2台をバスの両端に置き、両端に120Ωずつ終端を入れます。本基板のJP2を閉じ、UNO側にも120Ωを1個有効にしてください。モジュールに終端抵抗がある場合は、それを使用します。電源OFFでCAN_HとCAN_L間を測った場合の目安は約60Ωです。

## Arduino IDEの設定と書き込み

このPCには受信側用のArduino-Pico 6.2.0とACAN2040 1.0.6、送信側用のArduino UNO R4 Boards 1.6.0が導入済みです。Arduino_CANはUNO R4用ボードパッケージに含まれています。

1. このフォルダの `can_receive.ino` を開き、以下を選びます。

   | 項目 | 選択 |
   | --- | --- |
   | Board | Generic RP2350 |
   | Chip Variant | RP2350A |
   | Flash Size | 2MB (no FS) |
   | CPU Speed | 150 MHz |
   | CPU Architecture | ARM |
   | Optimize | **Optimize More (-O2)** |
   | USB Stack | Pico SDK |
   | Upload Method | Default (UF2) |

   CAN処理には、[can2040のビルド推奨設定](https://github.com/KevinOConnor/can2040/blob/master/docs/API.md#compiling)に合わせて `-O2` を使用します。追加のボードマネージャURLとACAN2040の導入方法は[共通説明](../README.md#arduino-ideの設定)にあります。

2. BOOTを押したままRESETを押して離し、その後BOOTを離します。「UF2 Board」を選んで書き込みます。BOOTを押しながらUSB接続する方法も使えます。
3. 書き込み後に現れるRP2354A基板のCOMポートを選び、シリアルモニタを **115200bps** で開きます。
4. 別のIDEウィンドウで[UNO R4送信スケッチ](../uno_r4_can_sender/uno_r4_can_sender.ino)を開き、実物に合うUNO R4 MinimaまたはWiFiと、そのCOMポートを選んで書き込みます。
5. CAN配線・終端・受信側の起動を確認してから、**UNO側のシリアルモニタも115200bpsで開きます**。提供コードと同じ `while (!Serial)` があるため、Minimaはモニタ接続後にCANを開始します。WiFiはこのコアではモニタ接続を待たず起動後に送信します。起動表示を確認する場合はモニタを開いた状態でUNOをリセットしてください。

受信側は、シリアルモニタが閉じていてもCANの受信・ACK・カウント処理が続きます。モニタを開くと起動情報と現在のカウントを表示します。文字を送信する操作は不要です。

## 表示例と合格条件

RP2354A側の表示例です。

```text
CAN receive test: 500 kbps, RX=GPIO19 TX=GPIO20, PIO0.
Expect STD ID 0x012, DLC=5, ASCII hello.
Expect EXT ID 0x00ABCDEF, DLC=5, ASCII world.
CAN ACK enabled; application RX only.
STATUS rx=0 hello_ok=0 world_ok=0 parse_errors=0 driver_overflows=0 queue_drops=0
RX #1 id=0x012 STD dlc=5 data=68 65 6C 6C 6F ascii="hello"
STD hello OK (count=1)
RX #2 id=0x00ABCDEF EXT dlc=5 data=77 6F 72 6C 64 ascii="world"
EXT world OK (count=1)
```

`STD hello OK` と `EXT world OK` が交互に出て、`hello_ok` と `world_ok` がそれぞれ増えれば、両種類の受信内容を確認できます。起動後のカウントはシリアルモニタを開くまでにも進むため、最初の表示が1より大きい場合があります。

5秒ごとに統計を表示します。`parse_errors` はCANデータ解析でのエラー回数、`driver_overflows` はドライバの受信処理が追い付かなかった通知回数、`queue_drops` は表示処理へ渡す受信キューからあふれたフレーム数です。正常な試験ではこれらが増えずに受信が続くことを確認してください。5秒間フレームが届かない場合は未受信メッセージを表示します。

UNO側の `accepted (rc=1)` はドライバが送信要求を受け付けたことを示します。相手に届いたことは、上記のRP2354A側の表示で確認してください。提供コードの `rc == 1` は、導入済みの[Arduino_CAN実装](https://github.com/arduino/ArduinoCore-renesas/blob/1.6.0/libraries/Arduino_CAN/src/R7FA4M1_CAN.cpp)に合っています。

受信されない場合は、UNO側モニタが開いているか、ボードごとのTX/RX端子、500kbps、CAN_H/CAN_L、共通GND、終端、UNO側ATA6561のVDD/VIO/STBYを確認してください。受信側が起動する前に送信を開始して失敗が続いた場合は、受信側を起動してからUNOをリセットし、モニタを再接続します。

未受信が続く場合は、更新したUNO送信スケッチの `CAN EVENT` 診断表示も確認してください。[未受信時の診断手順](../uno_r4_can_sender/README.md#未受信時の診断)に、両端終端、電源測定、再試験の順序を記載しています。

以前の[ESP32用スケッチ](../esp32_twai_test/esp32_twai_test.ino)は標準ID `0x123` を送るため、この版ではフレーム表示のみとなり、`hello_ok` の一致には数えません。

## ビルド済みファームウェアを使う

同梱の `can_receive.uf2` をBOOTモードのUSBドライブへコピーする方法でも書き込めます。この方法では受信側のコンパイルやライブラリ追加は不要です。書き込み後はArduino IDEでRP2354A基板のCOMポートを選び、シリアルモニタを115200bpsで開いてください。

## 検証

2026-10-13、Arduino IDE同梱のArduino CLI 1.2.0、Arduino-Pico 6.2.0、ACAN2040 1.0.6を使い、上記設定で受信側のコンパイル成功を確認しました。プログラム容量は57,768バイト、RAM使用量は11,144バイトです。CANドライバの `-O2` ビルドと、受信コールバックのRAM配置も確認しています。同梱のUF2をこのビルドで更新しました。送信側もArduino UNO R4 Boards 1.6.0に含まれるArduino_CANを使用し、Minima・WiFi両方のコンパイル成功を確認しました。容量の記録は[送信側の説明](../uno_r4_can_sender/README.md#検証)にあります。

受信側では、以前確認したライブラリとSDKのレジスタ定義の重複、およびライブラリ内の未使用引数の警告が出ます。作成した受信スケッチ由来の警告はありません。2026-10-13、このPCからRP2354AとUNO R4 Minimaの両方へ書き込み、標準・拡張フレームの実機受信を確認しました。両方の書き込み後の2区間では75件をすべて正しく受信し、キューのあふれは0でした。解析エラーが1回増え、その後の45秒では増えていません。終端は利用者の申告では片側のみ120Ωです。詳細は[実機調査記録](hardware_test_2026-10-13.md)を参照してください。UNO R4 WiFiの実機通信は未確認です。
