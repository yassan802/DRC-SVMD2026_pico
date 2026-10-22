# UNO R4のCAN送信テスト

Arduino UNO R4 Minima／WiFiから、500kbpsで標準ID `0x12` の `hello` と拡張ID `0xABCDEF` の `world` を1秒ごとに交互に送ります。提供された送信コードの通信条件と `rc == 1` の判定を維持し、起動時のCAN端子表示、各フレームのID・内容、戻り値の表示、CANイベントの診断表示を追加しました。

## Arduino IDE

1. ボードマネージャで **Arduino UNO R4 Boards** を使用します。このPCには **1.6.0** が導入済みです。**Arduino_CANはこのボードパッケージに付属するため、別途ライブラリをインストールする必要はありません。**
2. `uno_r4_can_sender.ino` を開き、実物に合わせて **Arduino UNO R4 Minima** または **Arduino UNO R4 WiFi** とUNOのCOMポートを選び、書き込みます。
3. [受信側の説明](../can_receive/README.md)に従ってCANトランシーバ、CANバス、終端を配線し、RP2354A側を起動します。
4. UNO側のシリアルモニタを **115200bps** で開きます。提供コードと同じ `while (!Serial)` があるため、Minimaはモニタ接続後にCANを開始します。WiFiはこのコアではモニタ接続を待たず起動後に送信します。起動表示を確認する場合はモニタを開いた状態でUNOをリセットしてください。

## ATA6561との接続

| ATA6561端子 | UNO R4 Minima | UNO R4 WiFi |
| --- | --- | --- |
| TXD（1番） | D4 | D10 |
| RXD（4番） | D5 | D13 |
| VDD（3番）、VIO（5番） | 5V | 5V |
| VSS（2番）、STBY（8番） | GND | GND |

CANL（6番）をRP2354A基板J7/J8の2番、CANH（7番）を3番、共通GNDを1番へ接続します。両端の120Ω終端も有効にします。

UNO R4側の信号は5Vなので、ATA6561のVIOにも5Vを使います。以前のESP32用VIO=3.3Vから変更してください。RP2354A基板側のVIOは3.3Vです。機種ごとのCAN端子は[Minima](https://github.com/arduino/ArduinoCore-renesas/blob/1.6.0/variants/MINIMA/pins_arduino.h)と[WiFi](https://github.com/arduino/ArduinoCore-renesas/blob/1.6.0/variants/UNOWIFIR4/pins_arduino.h)の公式定義を確認しています。

## 表示例

Minimaの場合の例です。WiFiでは2行目が `CAN TX=D10 RX=D13` になります。

```text
CAN Sender: 500 kbps
CAN TX=D4 RX=D5
accepted means queued; verify reception on the RP2354A.
TX STD id=0x012 DLC=5 ASCII=hello: accepted (rc=1)
TX EXT id=0x00ABCDEF DLC=5 ASCII=world: accepted (rc=1)
```

`accepted` は送信要求の受け付けを示します。相手への到達は、RP2354A側モニタの `STD hello OK` と `EXT world OK` で確認します。送信失敗時は `failed (rc=...)` と戻り値を表示します。両側の配線と受信側の起動を確認後、UNOをリセットしてモニタを再接続してください。

## 未受信時の診断

送信要求が `accepted` になった後にも、CANバスのエラーが発生する場合があります。1秒の待機中もライブラリの通知を確認し、発生すると次のように表示します。

```text
CAN EVENT code=0x2 ERROR_WARNING
CAN EVENT code=0x4 ERROR_PASSIVE
CAN EVENT code=0x8 BUS_OFF
CAN EVENT code=0x100 CHANNEL_ERROR
```

これは表示形式の例で、実機で上記の全イベントが必ず出ることを示すものではありません。ライブラリが保持する直近のイベントを表示します。エラー原因がACK不足、配線、ビットレート、電源のどれかまでは、この通知だけでは断定できません。`accepted` とイベント表示の両方、および同じ試験時間のRP2354A側ログを確認してください。

2台だけの試験では、次の順番で再試験します。

1. 電源を切り、RP2354A側はJP2を閉じて120Ω終端を有効にし、UNO側にもCANH–CANL間へ120Ωを入れます。モジュールに付属の終端があればそれを使用します。両方の終端が有効な状態で、CANH–CANL間の合成抵抗は約60Ωです。
2. CANH同士・CANL同士・制御側GND同士の接続、UNO D4→TXD・D5←RXD、UNO側VDD/VIO=5V、STBY=GNDを確認します。
3. 受信側を起動した後、UNOをリセットしてシリアルモニタを115200bpsで開きます。
4. RP2354A側の `STD hello OK` と `EXT world OK`、UNO側のCANイベント表示を確認します。

終端が片側だけでも条件によって動作する場合があるため、片側だけだったことを未受信の原因とは断定しません。両端を終端して条件を整えてから、再試験してください。

未受信が続く場合は、RP2354A基板のATA6561のVDD（3番）を、同じICのGND（2番）を基準に実測してください。USB給電はダイオードを通るため、USB端子の電圧とICに届く電圧が異なる場合があります。推奨VDD範囲は4.5～5.5V、RP2354A側VIO（5番）は3.3V、STBY（8番）はLOWです。[ATA6561データシート](https://ww1.microchip.com/downloads/en/DeviceDoc/ATA6560-ATA6561-High-Speed-CAN-Transceiver-DS20005991A.pdf)

## 検証

2026-10-13、Arduino IDE同梱のArduino CLI 1.2.0とArduino UNO R4 Boards 1.6.0で、CANイベントの診断表示を追加した最新版もMinimaとWiFiの両設定によるコンパイル成功を確認しました。

| 対象 | フラッシュ使用量 | RAM使用量 |
| --- | --- | --- |
| UNO R4 Minima | 53,008バイト | 5,384バイト |
| UNO R4 WiFi | 56,496バイト | 7,820バイト |

ボードコアとArduino_CAN内の警告が出ますが、ビルドは成功しています。作成した送信スケッチ由来の警告はありません。2026-10-13、このPCからUNO R4 Minimaへ書き込み、RP2354Aとの標準・拡張CAN通信を確認しました。詳細は[実機調査記録](../can_receive/hardware_test_2026-10-13.md)を参照してください。UNO R4 WiFiの実機通信は未確認です。
