# Cardputer ADV ISS Tracker

M5Stack Cardputer ADV と外付けLCD (GMT024-08-SPI8P, ST7789 240x320) にISSの位置と軌道を表示します。本体ディスプレイには方位・仰角と可視パスを表示します。

## 配線 (EXT 14P)
GND=GND, VCC=3.3V, SCL=G40, SDA=G14, RST=G3, DC=G6, CS=G5, BL=G4
(EXTには3.3Vがないため、5VOUTから3.3Vレギュレータを通すか、拡張アダプタの3.3V出力を使います)

## 使い方
`include/secrets.h.example` を `include/secrets.h` にコピーして編集し、PlatformIOで書き込みます。
キー: `t` 軌道データ更新 / `i` 外部LCDの色反転

## データとライブラリ
- [CelesTrak](https://celestrak.org/) / [Natural Earth](https://www.naturalearthdata.com/)
- [M5Cardputer](https://github.com/m5stack/M5Cardputer) / [Sgp4-Library](https://github.com/Hopperpop/Sgp4-Library)

## ライセンス
MIT
