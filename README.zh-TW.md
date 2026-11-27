[English](README.md) | 繁體中文
# Arduino BOMB Prop（炸彈道具）

使用 Arduino（ATmega8A / Arduino 相容板）、4x4 矩陣鍵盤與 16x2 LCD 製作的炸彈倒數道具，適合桌遊、密室逃脫、劇本殺或生日驚喜等情境。

> 注意：本專案僅為遊戲/表演用道具，不含任何真實爆炸物。請勿放置於公共場所，也請避免外型被誤認為真實危險物品。

## 演示影片

[![DIY Arduino Bomb Prop for Games — Defuse It or BOOM!](https://img.youtube.com/vi/COiXi2ehVNQ/hqdefault.jpg)](https://www.youtube.com/watch?v=COiXi2ehVNQ)

> 點擊上方圖片即可在 YouTube 觀看本專案的實際操作演示！

## 功能特色

- 輸入啟動密碼後開始倒數，預設倒數 40 秒，可自行設定 1–999 秒
- 可自訂拆除密碼（最多 16 位數）
- 倒數 10 秒內蜂鳴器與 LED 加速閃爍
- 隨機事件：增加 10 秒、減少 10 秒，或直接爆炸
- 啟動前密碼提示功能
- 蜂鳴器、LED、背光可一鍵開關
- 連按三次 D 鍵關機，10 秒後重啟
- 爆炸或拆除後按 `*` 可回到待機畫面，不需重新開機（已設定的時間與拆除密碼會保留）

## 硬體需求

| 元件 | 說明 |
|---|---|
| 微控制器 | ATmega8A-PU（或 Arduino Uno/Nano 等相容板） |
| 顯示器 | 16x2 LCD(HD44780,4 位元模式) |
| 鍵盤 | 4x4 鍵盤模組，或 16 顆按鍵自組 |
| 被動蜂鳴器 | 搭配電晶體（C1815）驅動 |
| LED | 黃色 LED + 限流電阻 |
| 電源 | 3 顆 AA 電池 + 電源開關 |
| 其他 | 電容、電阻（LCD 背光/對比等） |

若 LCD 背光電流超過 20mA，請務必使用電晶體驅動。

接線示意圖（Fritzing）：

![電路圖](docs/circuit.jpg)

## 腳位對照

| 功能 | 腳位 |
|---|---|
| LCD (RS, E, D4, D5, D6, D7) | A0, A1, A2, A3, A4, A5 |
| LED | D2 |
| LCD 背光（BACKLIGHT） | D3 |
| 蜂鳴器 | D4 |
| 鍵盤列 (Row 1–4) | D5, D6, D7, D8 |
| 鍵盤欄 (Col 1–4) | D12, D11, D10, D9 |

## 軟體需求

- Arduino IDE
- 函式庫：[Keypad](https://github.com/Chris--A/Keypad)（可由函式庫管理員安裝）
- `LiquidCrystal`、`avr/wdt.h` 為內建，無需另外安裝

## 上傳步驟

### A. Arduino Uno / Nano
1. 函式庫管理員安裝 **Keypad**。
2. 開啟 `src/Arduino-BOMB-Prop.ino`，選對板子與連接埠後上傳。

### B. 裸晶片 ATmega8A-PU
1. **安裝 MiniCore**：「偏好設定 → 額外的板子管理員網址」加入
   `https://mcudude.github.io/MiniCore/package_MCUdude_MiniCore_index.json`，
   再到板子管理員安裝 **MiniCore**（MCUdude）。
2. **板子選 MiniCore → ATmega8**，Tools 建議設定：
   - Clock：`8 MHz internal`（本接線無晶振；3×AA 電池會掉到 4.5V 以下，不建議 16 MHz external）
   - BOD：`2.7V`
   - Bootloader：`Yes`（之後可用 USB-TTL 上傳）或 `No`（全程走 ISP）
3. **接 ISP 燒錄器**（USBasp，或拿 Uno/Nano 燒「ArduinoISP」範例當燒錄器）：

   | ISP 訊號 | ATmega8A 實體腳 |
   |---|---|
   | MOSI | 17(PB3) |
   | MISO | 18(PB4) |
   | SCK  | 19(PB5) |
   | RESET| 1(PC6) |
   | VCC / GND | 7、20 / 8、22 |

   用 Arduino as ISP：Uno 的 D11/D12/D13/D10 接 MOSI/MISO/SCK/RESET，
   Uno 的 RESET–GND 間加 10µF 電容，IDE 程式員選「Arduino as ISP」。
4. **先按「Burn Bootloader」**：這一步會一併寫入時鐘 fuse。
   出廠是內部 1MHz，跳過這步就以 8/16MHz 編譯，倒數與音效會慢 8/16 倍。
   ⚠️ 沒接晶振切勿選 external clock，晶片會停擺，需注入外部時鐘才能救回。
5. **上傳程式**：
   - Bootloader=Yes：USB-TTL 接 `TX→腳2（RXD）`、`RX→腳3（TXD）`、共地，
     `DTR→100nF→腳1（RESET）` 可自動重置，之後如同 Uno 直接上傳。
   - Bootloader=No：每次用「以燒錄器上傳」（Ctrl+Shift+U）。

## 鍵盤配置

```
[1] [2] [3] [A]
[4] [5] [6] [B]
[7] [8] [9] [C]
[*] [0] [#] [D]
```

## 操作說明

### 待機畫面（ENTER PASSWORD）

| 按鍵 | 功能 |
|---|---|
| 0–9 | 輸入啟動密碼（顯示為 `*`） |
| `*` | 清除輸入 |
| `#` | 確認；密碼正確即啟動倒數，錯誤顯示 `ERR` |
| `A` | 設定倒數時間（SET TIME），輸入秒數後按 `#` 確認（範圍 1–999，超出自動修正；未輸入數字就按 `#` 則維持原設定並回到待機） |
| `B` | 設定拆除密碼（SET DEFUSE），輸入後按 `#` 確認；未輸入任何數字就按 `#` 會顯示 `EMPTY! ENTER...` 並繼續等待 |
| `C` | 顯示下一位正確數字 1 秒並自動填入，間隔 ≥3 秒 |

預設啟動密碼為 `7355608`（可於程式碼中修改）。

### 倒數中（BOMB ARMED）和拆除模式

| 按鍵 | 功能 |
|---|---|
| `B` | 進入拆除模式，輸入拆除密碼 |
| `A` | 觸發隨機事件（45% +10 秒、45% -10 秒、10% 直接爆炸）；若 -10 秒後時間歸零則立即爆炸 |
| `C` | 切換蜂鳴器、LED、背光的開/關 |

拆除模式中仍可使用 `A`、`C`，倒數也不會停止；進入後無法取消，只能拆除或爆炸。輸入密碼後按 `#`：正確即拆除成功（DEFUSED! GOOD JOB!）；錯誤，或尚未設定拆除密碼，則立即爆炸。`*` 可清除輸入。

### 結果

所有按鍵都會發出短促的按鍵音（蜂鳴器關閉時除外）。

- 爆炸：LCD 顯示 `!!! BOOM !!!` 與 `GAME OVER`，且背光會被強制開啟，蜂鳴器與 LED 持續閃爍
- 拆除成功：LED 與背光恆亮
- 以上兩種結果都可按 `*` 回到待機畫面（蜂鳴器、LED、背光開關會恢復預設）

### 關機

在待機、設定與倒數中，連續快按三次 `D`（每次間隔不到 1 秒），系統關閉顯示與輸出，10 秒後透過看門狗重新啟動。爆炸或拆除後不會觸發關機，請按 `*` 回到待機。

## 使用流程範例

1. 開機後按 `A`，輸入秒數（例如 `60`），按 `#`。
2. 按 `B`，輸入拆除密碼（例如 `6789`），按 `#`。
3. 輸入啟動密碼（預設 `7355608`）按 `#`，開始倒數。
4. 倒數中按 `B`，輸入 `6789` 後按 `#` 即可拆除。

## 可自訂項目

| 項目 | 位置 |
|---|---|
| 啟動密碼 | `CORRECT_PASSWORD` |
| 預設倒數秒數 | `countdownTime`、`configuredTime`（兩者同值） |
| 隨機事件機率與秒數 | `handleRandomEvent()` |
| 腳位 | 檔案開頭的 `#define` 與 `rowPins` / `colPins` |

## 已知限制

- 隨機種子讀取 A6；ATmega8A-PU（DIP-28）沒有 A6 腳，讀值為浮接雜訊，仍會搭配 `millis()`/`micros()` 增加變化
- 重啟後設定的時間與拆除密碼不會保存（未使用 EEPROM）
- 隨機事件（`A` 鍵）使用 `delay()`，執行期間（約 1.5 秒）倒數會暫停
- 倒數時間為整數秒，上限為 3 位數（999 秒）

## 授權

本專案採用 [MIT License](LICENSE) 授權。
