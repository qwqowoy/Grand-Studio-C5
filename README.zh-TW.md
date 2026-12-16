# Grand Studio C5

**Developer Preview — v0.1.0**

> Not just a sample library. An instrument.

[English](README.md)

Grand Studio C5 是一款以鋼琴演奏者及舞台演奏需求為核心設計的虛擬平台鋼琴，基於 Salamander Grand Piano V3 採樣，結合自主開發的整音系統、音訊處理及現代化操作介面。在台灣開發，由鋼琴演奏者主導整音，採用 AI 輔助軟體工程。

**原廠整音仍在調整。** 這是開發預覽版，跨硬體相容性與長時間穩定性仍在驗證。

## 安裝與演奏

[下載 Windows x64 完整安裝程式 · 1.44 GB](https://github.com/qwqowoy/Grand-Studio-C5/releases/download/v0.1.0-icon.1/GrandStudioC5-v0.1.0-Windows-x64-Setup.exe) · [校驗值與發行說明](https://github.com/qwqowoy/Grand-Studio-C5/releases/tag/v0.1.0-icon.1) · [使用手冊](docs/USER_GUIDE.zh-TW.md) · [英文版](docs/USER_GUIDE.en.md)

請選 GrandStudioC5-v0.1.0-Windows-x64-Setup.exe。預覽版未簽章，可能出現 SmartScreen 提示。先核對 SHA-256，再執行安裝。完整安裝含共用採樣，完成後可離線使用。軟體開啟後選音訊設定、裝置、MIDI 鍵盤與緩衝區，按套用。音訊介面支援時可從 ASIO 44.1 kHz / 128 samples 起試。

![演奏頁](docs/preview.png)

## 從觸鍵到演出

- Yamaha C5 原始錄音，88 鍵、16 層力度、24-bit / 48 kHz 立體聲，包含放鍵與踏板。錄音尾音可調，沒有完整物理建模。
- 自訂力度曲線、琴槌與起音、延音與制音、88 鍵逐鍵調整、EQ、七組空間與調變式混響。
- 32 個手動儲存格、單擊切換、MIDI 學習與 Program Change、舞台模式。獨立版自動保存工作狀態。VST3 由宿主保存各實例。繁中與英文介面。

## 環境

實測 Windows 10 22H2 x64、i7-9700、24 GB、IXO22、REAPER。建議估計 8 GB RAM 起，每實例約 2.5 GiB，安裝另預留 3 GB 系統碟。需可用的 ASIO 或 WASAPI 立體聲輸出。MIDI 鍵盤可選，也可點畫面琴鍵。高複音時偶有耗時尖峰。未在乾淨 Windows 虛擬機驗證。

## 介面 / Screens

| Voicing | User |
|---|---|
| ![Voice](docs/page0.png) | ![Slots](docs/p3-3zh.png) |
| ![Velocity](docs/page7.png) | ![Reverb](docs/page8.png) |
| ![Keys](docs/page6.png) | ![Audio](docs/audio.png) |

## 暫定方向 / Tentative roadmap

v0.1.0 Developer Preview → v0.2.0 Factory Voicing Update → v0.3.0 Public Beta → v0.9.0 Release Candidate → v1.0.0 Stable Release

## 授權與建置 / Licensing and build

[Build](CONTRIBUTING.md) · [Code AGPL-3.0-only](LICENSE) · [Third parties](THIRD_PARTY_NOTICES.md) · [Credits](CREDITS.md)

[Salamander Grand Piano V3](SAMPLE_LICENSE.md) © Alexander Holm, CC BY 3.0. Yamaha 僅指錄音樂器，無官方合作。Yamaha identifies the recorded instrument only. No affiliation or endorsement.

**Designed for Musicians. Designed in Taiwan.**
