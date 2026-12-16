# T9 刷卡出勤與上下車防跌提醒

> 教育部 115 智慧雨林產業創生人才育成計畫｜Capstone 專題（韌體專案）
>
> 對應痛點：痛點 15「接送打卡與上下車跌倒風險」、痛點 12「額度與核銷、出勤核對」。

## 簡介

本專案以 ESP32 為核心，結合 RC522 RFID 讀卡機與 FSR 壓力感測踏階墊，解決長輩接送場景的兩項問題：其一，長輩上車時刷卡，ESP32 讀取卡號並連同時間經 MQTT 上傳，作為出勤紀錄，後端可匯出月報表供額度核銷比對（核銷仍以官方系統為準）；其二，長輩踏上踏板時，FSR 偵測到壓力，立即以 LED 燈號與蜂鳴器提醒隨車人員注意，預防上下車跌倒。本專案以 ESP32 程式（`.ino`）與說明文件為主，另附 MQTT 網頁儀表板 `index.html`。

## 網頁儀表板

- 線上儀表板（須先開 GitHub Pages）：https://tsengmo.github.io/t9-rfid-attendance-fall-alert/
- 訂閱 MQTT Topic `t9/attendance` 與 `t9/warn`（`wss://broker.emqx.io:8084/mqtt`），即時顯示最近刷卡卡號／時間、刷卡次數與踏板防跌警示；無資料時顯示 `--`。
- 注意：韌體預設 Broker 是區網 `192.168.0.100`，須把 `.ino` 的 `MQTT_IP` 改為 `broker.emqx.io` 後重新上傳，儀表板才收得到資料。FSR 壓力讀值未上傳，只上傳 `{"step":1}` 事件。

## 檔案說明

| 檔案 | 說明 |
| --- | --- |
| `T9刷卡出勤與上下車防跌提醒.ino` | ESP32 主程式（Arduino IDE 直接開啟即可編譯上傳） |
| `docs/程式及步驟.md` | 原始程式及步驟說明文件：零件清單、接線步驟、設定、測試方法與常見問題 |

## 硬體接線

### 零件清單

| 零件 | 數量 | 備註 |
| --- | --- | --- |
| ESP32 DevKit V1 開發板 | 1 | — |
| RC522 RFID 模組（13.56 MHz） | 1 | 8 針：SDA、SCK、MOSI、MISO、IRQ、GND、RST、3.3V |
| RFID 卡（Mifare S50） | N | 每位長輩一張 |
| FSR 0.95 吋壓力感測片 | 1 | 踏階墊 |
| 10 kΩ 電阻 | 1 | FSR 分壓用 |
| LED | 1 | 提醒燈 |
| 220 Ω 電阻 | 1 | LED 限流用 |
| 有源蜂鳴器 | 1 | — |
| 硬板或木片（踏板） | 1 | FSR 貼在踏面下方 |
| 麵包板與跳線 | 1 組 | — |

### 接線腳位表（以 `.ino` 程式碼為準）

| 零件端 | 接到 ESP32 | 說明 |
| --- | --- | --- |
| RC522 SDA（SS / CS） | GPIO 5 | SPI 晶片選擇（程式 `MFRC522(5, 4)` 第一個參數、`SPI.begin(18, 19, 23, 5)`） |
| RC522 SCK | GPIO 18 | SPI 時脈 |
| RC522 MOSI | GPIO 23 | SPI 主出從入 |
| RC522 MISO | GPIO 19 | SPI 主入從出 |
| RC522 RST | GPIO 4 | 程式 `MFRC522(5, 4)` 第二個參數 |
| RC522 3V3 | 3.3V | **勿接 5V** |
| RC522 GND | GND | — |
| RC522 IRQ | 不接 | 程式未使用 |
| FSR 一端 | 3.3V | — |
| FSR 另一端 | GPIO 32 | 此節點同時接 10 kΩ 電阻到 GND（分壓電路） |
| LED 陽極 | GPIO 25 | 中間串 220 Ω 電阻 |
| LED 陰極 | GND | — |
| 蜂鳴器 + | GPIO 26 | — |
| 蜂鳴器 − | GND | — |

> ⚠️ **接線表述差異提醒**：`.ino` 檔頭註解原本寫「RST=5, CS=4」，已經修正為與程式碼一致（CS=GPIO 5、RST=GPIO 4）；`docs/程式及步驟.md` 仍同時出現「SDA→19」與「CS→5」兩種說法。上表以**程式碼實際行為**為準：SDA（SS）接 GPIO 5、RST 接 GPIO 4、MISO 接 GPIO 19。實作前請以程式碼為準，勿僅依文件其中一種說法接線。

### 接線步驟

1. RC522 接 SPI：依上表接 SDA、SCK、MOSI、MISO、RST、3.3V、GND，IRQ 不用接。
2. FSR 分壓：3.3V → FSR → 節點 → GPIO 32；節點 → 10 kΩ → GND。
3. LED：GPIO 25 → 220 Ω → 陽極；陰極 → GND。
4. 蜂鳴器：+ → GPIO 26、− → GND。
5. FSR 貼在踏板（硬板／木片）下方，踩下去要平整受力。

## 使用方式／安裝步驟

### 1. 環境準備

- 安裝 [Arduino IDE](https://www.arduino.cc/en/software)。
- 在 Arduino IDE 安裝 ESP32 開發板支援（Boards Manager 搜尋 ESP32），開發板選擇 **ESP32 Dev Module**，上傳速度 115200。
- 安裝以下程式庫（程式庫管理員搜尋安裝）：
  - **MFRC522**（作者 octopod）
  - **PubSubClient**（MQTT 客戶端）
  - `SPI`、`WiFi`、`time` 為 ESP32 核心內建，無需另外安裝。

### 2. 修改必改設定

上傳前先開啟 `.ino`，修改檔案上方「必改設定」區（原始值皆為佔位符，**請勿直接使用**）：

```cpp
const char* WIFI_SSID = "YOUR_WIFI_SSID";   // 改為實際 Wi-Fi 名稱（僅支援 2.4 GHz，ESP32 不支援 5 GHz）
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";        // 改為實際 Wi-Fi 密碼
const char* MQTT_IP   = "192.168.0.100";  // 改為實際 MQTT Broker IP（預設埠 1883，無帳密驗證）
const int   PRESS_TH  = 1500;         // 壓力閾值（0~4095），先跑一次看序列值再微調
```

### 3. 上傳與測試

1. 以 USB 連接 ESP32，選擇正確連接埠，上傳程式。
2. **刷卡測試**：將 Mifare 卡靠近 RC522 模組 3 cm 內，序列監視器（115200）與 MQTT 後端應出現卡號（HEX）與時間。
3. **踏板測試**：手壓或踩上踏板，LED 亮起、蜂鳴器響一聲（1000 Hz、0.5 秒）。
4. **閾值校正**：開序列監視器記錄空載值（約 0~300）與加壓值（數千），把 `PRESS_TH` 設在兩者中間後重新上傳。

### 4. 程式邏輯

- **刷卡出勤**：有卡靠近 → 讀取 UID（HEX 字串）→ 取得當地時間（NTP `pool.ntp.org`，時區 UTC+8）→ 發布至 MQTT 主題 `t9/attendance`，訊息格式 `{"card":"<卡號>","time":"HH:MM:SS"}`。
- **踏階防跌提醒**：FSR 類比讀值 `> PRESS_TH`（預設 1500）→ LED 亮、蜂鳴 0.5 秒 → 發布至 MQTT 主題 `t9/warn`，訊息格式 `{"step":1}`；2 秒內不重複觸發。
- MQTT 客戶端 ID 為 `t9_gate`，連線至 `MQTT_IP:1883`；若斷線，程式會在每次迴圈嘗試重新連線。

## 常見問題

| 問題 | 排查方式 |
| --- | --- |
| 刷不出卡 | 卡距離模組 3 cm 內；確認供電 3.3V；RC522 只支援 Mifare 13.56 MHz 卡 |
| 蜂鳴器不響 | 確認是有源蜂鳴器且正極接 GPIO 26；無源蜂鳴器需音頻訊號（本程式 `tone()` 已可驅動） |
| 踏板誤觸發 | 調高 `PRESS_TH`；踏板下加緩衝讓壓力乾淨 |
| Wi-Fi 連不上 | ESP32 僅支援 2.4 GHz，請確認連接 2.4 GHz 頻段；檢查 SSID／密碼是否正確 |

## 延伸應用

- 後端把 `t9/attendance` 匯出月報表，供額度核銷比對（核銷仍以官方系統為準）。
- 車上版以行動電源供電；建議先於中心門口試行，再考慮行車環境（電源、震動、安全）。

## 技術棧

| 類別 | 內容 |
| --- | --- |
| 開發板 | ESP32 DevKit V1 |
| 開發環境 | Arduino IDE（ESP32 Dev Module，上傳速度 115200） |
| 感測／輸出 | RC522 RFID（MFRC522 程式庫，SPI）、FSR 壓力感測片（ADC，GPIO 32）、LED（GPIO 25）、有源蜂鳴器（GPIO 26，`tone()`） |
| 連網／通訊 | Wi-Fi（僅 2.4 GHz）、MQTT（PubSubClient，`t9_gate`，`t9/attendance`／`t9/warn`，Broker 埠 1883）、NTP 時間同步（`pool.ntp.org`，UTC+8） |
| 語言 | C++（Arduino 框架） |
