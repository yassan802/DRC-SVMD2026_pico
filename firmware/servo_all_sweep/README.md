# SV0～SV5 同時サーボテスト

DRC-SVMD2026_picoの6chサーボを、**0° → 45° → 90° → 135° → 180°** の順に同時に動かす専用スケッチです。各角度を500ms保持し、180°の次は0°へ戻って繰り返します。起動後は自動で動作し、シリアルモニタを開く操作は不要です。

## 接続と電源

| サーボ | RP2354AのGPIO | 基板コネクタ |
| --- | --- | --- |
| SV0 | GPIO11 | J11 |
| SV1 | GPIO10 | J12 |
| SV2 | GPIO9 | J18 |
| SV3 | GPIO3 | J19 |
| SV4 | GPIO2 | J20 |
| SV5 | GPIO1 | J21 |

制御側はUSBで給電し、サーボ側はJ9へ別途安定した5Vを供給します。J9は1番=GNDPWR、2番=+5VPです。USBだけではサーボ側へ給電されません。6個を同時に動かすため、6個分の始動電流と負荷に対応する電源を使用してください。

各サーボコネクタは1番=GNDPWR、2番=+5VP、3番=信号です。SG90は茶=GND、赤=電源、橙=信号です。制御側GNDとサーボ側GNDPWRはフォトカプラーで分離されています。

## TLP2348の極性

実装するICはTLP2348で、回路図・基板データの表記はTLP2361です。ユーザー確認済みの回路図どおりの配線を対象にしています。

```text
制御側3.3V → 330Ω → TLP2348の1番（アノード）
TLP2348の3番（カソード） → RP2354AのGPIO
TLP2348の5番（出力） → サーボ信号端子
```

TLP2348単体は入力LEDがONで出力LOW、OFFで出力HIGHです。入力LEDはGPIOの吸い込み駆動なので、回路全体では次の関係になります。

| GPIO | TLP2348の入力LED | サーボ信号 |
| --- | --- | --- |
| LOW | ON | LOW |
| HIGH | OFF | HIGH |

この二段の反転を考慮し、`INVERT_GPIO_PWM = false` としています。GPIOからは短いHIGHパルスを出すと、サーボ端子にも短いHIGHパルスが届きます。TLP2348の6番には+5VP、4番にはGNDPWRを接続します。[東芝TLP2348データシート](https://toshiba.semicon-storage.com/info/docget.jsp?did=14703&prodName=TLP2348)の端子図・真理値表と照合しています。

## 角度とパルス幅

秋月電子の[SG90資料](https://akizukidenshi.com/goodsaffix/SG90_a.pdf)の0.5～2.4ms、中央1.45msを使用し、資料の-90°～+90°を、このスケッチでは0°～180°として扱います。

| 指令角度 | HIGHパルス幅 |
| --- | --- |
| 0° | 500µs |
| 45° | 975µs |
| 90° | 1450µs |
| 135° | 1925µs |
| 180° | 2400µs |

周期は20ms（50Hz）です。6chのPWM周期を同期させ、角度変更時も6chへ同じ次周期で反映します。表の角度は指令値で、実際の角度にはサーボの個体差があります。端で強く唸る場合は停止し、`SERVO_MIN_US`・`SERVO_MAX_US`を実物に合わせて調整してください。DS3218などへ交換する場合も、その機種の仕様に合わせてパルス幅を変更してください。

## Arduino IDEで書き込む

1. LED・スイッチの試験と同じ、Earle F. Philhower氏の「Raspberry Pi Pico/RP2040/RP2350」コアを使用します。追加のボードマネージャURLは次のとおりです。

   ```text
   https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
   ```

2. このフォルダの `servo_all_sweep.ino` を開き、以下を選びます。Servoライブラリなどの追加ライブラリは不要です。

   | 項目 | 選択 |
   | --- | --- |
   | Board | Generic RP2350 |
   | Chip Variant | RP2350A |
   | Flash Size | 2MB (no FS) |
   | CPU Speed | 150 MHz |
   | CPU Architecture | ARM |
   | USB Stack | Pico SDK |
   | Upload Method | Default (UF2) |

3. BOOTを押したままRESETを押して離し、その後BOOTを離します。ポートの「UF2 Board」を選んで書き込みます。BOOTを押しながらUSB接続する方法も使えます。
4. 動作中の指令角度を確認する場合は、書き込み後に現れる基板のCOMポートを選び、シリアルモニタを115200bpsで開きます。

```text
SV0-SV5: 0 deg, 500 us
SV0-SV5: 45 deg, 975 us
SV0-SV5: 90 deg, 1450 us
SV0-SV5: 135 deg, 1925 us
SV0-SV5: 180 deg, 2400 us
```

## ビルド済みファームウェアを使う

同梱の `servo_all_sweep.uf2` をBOOTモードのUSBドライブへコピーして書き込む方法も使えます。書き込み後、サーボ電源が供給されていれば6chが自動で動作します。

## 検証

Arduino CLI 1.5.1、Arduino-Pico 6.2.0で、上記のボード設定によるコンパイル成功を確認しました。プログラム容量は52,332バイト、RAM使用量は9,636バイトです。実機への書き込み・サーボ信号の測定・動作確認は未実施です。
