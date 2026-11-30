# Omniduino M5Stack Command Tester

M5Stack本体の3ボタンでメニューを選択し、UART接続されたOmniduinoロボットカーへ各コマンドを送信するテスト用スケッチです。

## 対象機種

このスケッチは、3つの物理ボタンA/B/Cを持つ従来型M5Stack Core（Basic / Gray / Fire）を対象にしています。従来の `M5Stack` ライブラリを使用します。

M5Stack Core2、CoreS3、Stickシリーズなどはボタン・UARTポート構成やライブラリが異なるため、このままでは対象外です。

## ボタン操作

| ボタン | 操作 |
|---|---|
| A | 前のコマンドへ移動 |
| B | 選択中のコマンドを送信 |
| C | 次のコマンドへ移動 |

画面には選択項目、UARTコマンド文字列、キュー件数、モード、送信状態を表示します。

## UART設定

M5Stack Basic系のPORT C（青色）はUARTです。Basicの端子表ではPORT CのGPIOは17/16で、TX2/RX2として使います。スケッチの設定は次のとおりです。

```cpp
static const int UART_RX_PIN = 16;
static const int UART_TX_PIN = 17;
Serial2.begin(9600, SERIAL_8N1, UART_RX_PIN, UART_TX_PIN);
```

通常のUART配線では、M5Stack TX2（GPIO 17）を信号レベルを合わせたうえでOmniduinoのCameraポートRXへ接続し、GNDを共通にします。Omniduinoからは返信が来ないため、M5Stack RX2（GPIO 16）はこのライブラリでは使用しません。



## テスト項目

- 回転：左、右、停止
- 速度：速度パラメータ増加、減少
- ブザー：ブザー鳴動
- RGB：Breathing、Marquee、Water、Colorful、消灯
- 音楽：5曲、停止
- モード：Around、Avoid、Translation、手動
- ジョイスティック：中央、X/Yの最小値・最大値
- サーボ：0、45、90、135、180度
- ライブラリ独自機能：緊急停止


## 操作上の注意

- 起動時に手動モード `$Mode,00#` をキューへ登録します。
- 自律モード（Around / Avoid / Translation）を選んだ後は、ファームウェアがMode以外のコマンドを無視するため、手動モードへ戻すまで他のテストコマンド送信を制限します。
- 自律走行モードをテストする際は、車体が動いても安全な場所で実施してください。
- キュー送信モードで、`update()`をloop内で繰り返し呼び出します。`delay()`は使用しません。
- 画面の `UART sent (no ACK)` はM5StackからUARTへ送信できたという意味で、Omniduino側でコマンドが実行されたことを確認したものではありません。
- 緊急停止もUARTコマンドによる停止要求です。物理的な停止装置の代わりではありません。

## 送信間隔

- 通常コマンド：50ms
- Mode / RGB / Buzzer後：500ms
- 音楽関連：900ms

Omniduinoファームウェアのブロッキング処理を考慮した初期値です。実機で受信・動作を確認して調整してください。
