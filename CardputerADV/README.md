# Cardputer ADV ISS Tracker

M5Stack Cardputer ADV と外付けLCD (GMT024-08-SPI8P, ST7789 240x320) にISSの位置と軌道を表示します。本体ディスプレイには方位・仰角と可視パスを表示します。

![画像](./images/CardputerISS_S.jpeg]

## 配線 (EXT 14P)：外部ディスプレイ（SPI接続）

|LCD|EXTピン番号|表記|注意|
|----|:---:|----|---|
|GND|4|GND||
|VCC|6（下記参照）|5VOUT|5V対応の場合|
|SCL|7|G40||
|SDA|9|G14||
|RST|1|G3||
|DC|5|G6||
|CS|13|G5||
|BL|3|G4||

(EXTには3.3Vがないため、3.3v対応のディスプレイの場合は 5VOUT(6) から3.3Vレギュレータを通すか、拡張アダプタの3.3V出力を使います)

## 使い方
`include/secrets.h.example` を `include/secrets.h` にコピーして編集し、PlatformIOで書き込みます。
キー: `t` 軌道データ更新 / `i` 外部LCDの色反転

## データとライブラリ
- [CelesTrak](https://celestrak.org/) / [Natural Earth](https://www.naturalearthdata.com/)
- [M5Cardputer](https://github.com/m5stack/M5Cardputer) / [Sgp4-Library](https://github.com/Hopperpop/Sgp4-Library)

## ライセンス
MIT
