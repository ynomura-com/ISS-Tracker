# CYD ISS Tracker

ISSの位置と軌道を CYD (ESP32-2432S028R) に表示します。


![画像](./images/CYD_IT_S.jpeg)


- 現在位置、過去45分の軌跡、これから93分の予測軌道、可視範囲
- 緯度・経度・高度・速度、方位・仰角・距離、次回パス(仰角10°以上、日照条件は未考慮)

## 使い方
`include/secrets.h.example` を `include/secrets.h` にコピーして編集し、PlatformIOで書き込みます。
環境は `cyd2usb`(初期値) / `cyd` / `cyd_st7789` から選びます。

## データとライブラリ
- 軌道データ: [CelesTrak](https://celestrak.org/) (APIキー不要)
- 地図: [Natural Earth](https://www.naturalearthdata.com/) (パブリックドメイン)
- [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) / [Sgp4-Library](https://github.com/Hopperpop/Sgp4-Library)

## ライセンス
MIT
