# ISS Tracker

ISSの位置と軌道を表示します。

![サンプル画像](./images/ISS_Tracker.png)

## 対応するコントローラ
* CYD (Cheep Yellow Display)
* CardPuter ADV ＋ 外部ディスプレイ

使用するコントローラによって該当するディレクトリをご覧ください。

## 概要

- 現在位置、過去45分の軌跡、これから93分の予測軌道、可視範囲
- 緯度・経度・高度・速度、方位・仰角・距離、次回パス(仰角10°以上、日照条件は未考慮)

## 使い方
`include/secrets.h.example` を `include/secrets.h` にコピーして編集し、PlatformIOで書き込みます。

## データとライブラリ
- 軌道データ: [CelesTrak](https://celestrak.org/) (APIキー不要)
- 地図: [Natural Earth](https://www.naturalearthdata.com/) (パブリックドメイン)
- [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) / [Sgp4-Library](https://github.com/Hopperpop/Sgp4-Library)

## ライセンス
MIT
