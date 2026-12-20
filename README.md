# GrooveDust — Analog Vinyl VST3 Plugin

深色類比硬體風格的黑膠唱盤模擬外掛，以 **C++17 + JUCE 8** 開發。重現 1930–2000 各年代黑膠與留聲機的諧振頻率響應、針壓磨損、唱盤機械／電流／灰塵／刮痕雜訊、無聲像飄移的音高晃動（Warp），以及 4 秒重唱盤停轉與平滑馬達加速啟動效果。

## 特色亮點

- **精準年代諧振濾波（1930–2000）**：以雙二階諧振高通／低通（Resonant Biquad HPF + LPF）模擬各年代唱盤與喇叭頻寬，保留經典復古中高頻通透感，並可透過 `LO-CUT` / `HI-CUT` 自由微調截頻點。
- **立體聲鎖定 Warp（Stereo-Locked Pitch Modulation）**：左右聲道共用單一 LFO 相位與平滑延遲線，避免傳統雙相位調變造成的聲像左右飄移，提供 4 種唱盤晃動模型。
- **自然多層次黑膠表面雜訊**：Mechanical、Electrical、Dust、Scratch 位於年代濾波後級（不會被 1930 高通吃掉低頻滾動或 50/60 Hz 哼聲），並透過雙頻帶 power-law 隨機噼啪與 RPM 同步刮痕營造真實黑膠質感。
- **4 秒重唱盤停轉 + 無硬切馬達啟動（Spin Down）**：按下後呈現 4 秒重唱盤慣性降速停轉；放開後以 0.55 秒高扭力馬達加速曲線搭配 S 型餘弦 crossfade 無縫接回即時音訊。
- **簡潔直覺的類比硬體介面**：`780 × 472` 雙卡片格局，內含金屬刻度發光旋鈕、動態旋轉黑膠徽章與 LED 狀態按鈕。

---

## 介面與操作元件說明

### 頂部控制列（Header）

| 元件 | 範圍 / 預設 | DSP 原理 | 聽感效果 |
|---|---|---|---|
| **IN** | `-24 ~ +12 dB`（預設 `0.0 dB`） | 輸入前級增益 | 調整進入 `WEAR` 飽和與整個類比鏈的訊號推力；推高會讓磨損飽和更明顯。 |
| **OUT** | `-24 ~ +12 dB`（預設 `0.0 dB`） | 輸出增益 + 連續軟限幅（`0.90` 以上平滑 `tanh` 壓縮） | 補償總音量並防止數位削波破音。 |

### 左卡：SURFACE & NOISE（黑膠表面與雜訊）

| 元件 | 預設 | DSP 原理 | 聽感效果 |
|---|---|---|---|
| **MECHANICAL** | `0.0%` | 3 階粉紅雜訊經 `65 Hz` 帶通（低頻滾動）與 `140 Hz` 帶通（軸承微震），並隨 RPM 轉速調變振幅 | 唱盤馬達運轉與底座傳導的低頻沉悶滾動聲，停轉時會隨轉速自然消失。 |
| **WEAR** | `10.0%` | 不對稱軟飽和（加入偶次諧波＋12 Hz DC blocker）＋隨程度連動收縮的高通（`20 → 140 Hz`）與 24 dB/oct 低通（`19.5 kHz → 2.1 kHz`） | 模擬反覆播放後的唱片溝槽磨損：柔化數位刺耳高頻、收緊極低頻並增加微溫潤的類比厚度。 |
| **ELECTRICAL** | `0.0%` | `50/60 Hz` 基頻與 2/3/5 次諧波接地哼聲＋`1.5–9 kHz` 帶通前級底噪 | 老式唱放與擴大機的交流電哼聲與微弱嘶嘶聲（不受唱盤停轉影響）。 |
| **DUST** | `12.0%` | 兩層架構：微弱連續溝槽底氣（high-passed pink air）＋ power-law 振幅分布的雙頻帶隨機脈衝（`5.4 kHz` 尖脆點／`1.9 kHz` 溫厚點），並依年代柔和收斂高頻 | 真實黑膠的細碎灰塵噼啪與空氣顆粒感，細小微粒多、偶爾出現較大顆粒，不會呆板重複。 |
| **SCRATCH** | `0.0%` | 與 RPM 轉速同步、每圈帶微幅角度抖動的 `1.2 ms` 短脈衝，分流至 `240 Hz`（針跳悶響）與 `3.6 kHz`（尖銳刮點） | 唱片表面單道髮絲刮痕每轉一圈規律出現的「啵／喀」爆音。 |

### 右卡：TONE & WARP（年代音色與唱盤晃動）

| 元件 | 預設 | DSP 原理 | 聽感效果 |
|---|---|---|---|
| **LO-CUT** | `818 Hz`（隨 Era 連動） | 可調式高通濾波器（`20 Hz – 2 kHz`），繼承當前年代的諧振 Q 值 | 切除低頻；數值越高聲音越輕薄、越接近老式留聲機或收音機。 |
| **HI-CUT** | `3.9 kHz`（隨 Era 連動） | 可調式低通濾波器（`800 Hz – 20 kHz`），繼承當前年代的諧振 Q 值 | 切除高頻；數值越低聲音越溫暗復古，搭配高 Q 值能保留清晰的中高頻輪廓。 |
| **WARP** | `0.0%` | 立體聲鎖定分數延遲線（Cubic 插值，最大 ±4 ms 擺幅，二次方曲線） | 唱片受熱變形或軸心偏心造成的週期性音高微晃（Wow / Flutter），聲像穩定居中不左右飄移。 |
| **ERA** | `1930` | 切換 6 組經典年代諧振曲線（`1930` / `1950` / `1960` / `1970` / `1980` / `2000`），同時自動帶入對應的 `LO-CUT` / `HI-CUT` 與諧振 Q 值 | 一鍵切換從 1930 留聲機窄頻通透感、1950–1970 暖厚黑膠到 1980–2000 寬頻微柔化音色。 |
| **RPM** | `33 RPM` | 切換唱盤轉速（`33.3` / `45` / `78 RPM`） | 改變 Warp 晃動週期、Mechanical 轉動起伏與 Scratch 每圈出現頻率。 |
| **MODEL** | `Sine` | 4 種 Warp LFO 波形：`Sine`（純慢晃）、`Asymmetric`（不對稱壓片）、`Flutter`（高次諧波抖動）、`Drift`（隨機慢漂移） | 控制音高晃動的幾何手感，從平滑夢幻到老舊不規則唱盤。 |
| **MAINS** | `60 Hz` | 切換交流電頻率（`50 Hz` 歐規 / `60 Hz` 美台日規） | 改變 `ELECTRICAL` 電流哼聲的基頻音高。 |

### 底部功能列（Action Bar）

| 元件 | DSP 原理 | 聽感效果 |
|---|---|---|
| **LO-FI** | `~14.7 kHz` 降取樣（Sample-and-Hold）＋ 12-bit 量化 ＋ `6.5 kHz` 溫和抗混疊低通 | 經典 80–90 年代 12-bit 復古取樣機風格的顆粒粗獷感。 |
| **MONO** | `0.5 * (L + R)` 單聲道混縮 | 將立體聲收束至正中央，重現早期單聲道黑膠唱片聽感。 |
| **SPIN DOWN** | 8 秒環形緩衝，按下後以 `4.0 秒` 重唱盤曲線（`pow(1 - t/4, 1.35)`）降速至靜止；放開後以 `0.55 秒` 馬達加速曲線並於後半段用餘弦 S 曲線無縫淡回即時音訊 | 按下即呈現黑膠斷電慢停下墜效果，放開後像直驅唱盤重新通電拉回原速且完全不硬切爆音。 |

---

## 訊號流程（Signal Flow）

```mermaid
flowchart LR
    IN["Input Gain"] --> SD["Spin Down / Up<br/>(8s Ring Buffer)"]
    SD --> WRP["Stereo-Locked Warp<br/>(Cubic Delay)"]
    WRP --> WR["Wear<br/>(Asym Sat + HPF/LPF)"]
    WR --> ERA["Era & Filter<br/>(Resonant Lo-Cut / Hi-Cut)"]
    ERA --> LF["Lo-Fi<br/>(14.7kHz / 12-bit)"]
    LF --> NOISE["Surface & Noise<br/>(Mech / Elec / Dust / Scratch)"]
    NOISE --> MN["Mono Sum"]
    MN --> OUT["Output Gain +<br/>Soft Ceiling"]
```

---

## Windows 編譯需求與步驟

### 環境需求
1. **Visual Studio 2022**（或 Visual Studio Build Tools，需勾選「使用 C++ 的桌面開發」）
2. **CMake**（3.22 以上，加入系統 PATH）
3. **Git**（首次建置時 CMake 會透過 `FetchContent` 自動下載 JUCE 8.0.4，不需手動安裝 SDK）

### 一鍵編譯
直接雙擊執行 **`build.bat`**，或在專案根目錄的終端機執行：

```powershell
.\build.bat
```

建置完成後的產出位置：
- **VST3 外掛**：`build\GrooveDust_artefacts\Release\VST3\GrooveDust.vst3`
- **獨立測試程式**：`build\GrooveDust_artefacts\Release\Standalone\GrooveDust.exe`

### 安裝到 DAW
將整個 `GrooveDust.vst3` 資料夾複製到：

```text
C:\Program Files\Common Files\VST3\
```

重新啟動或重新掃描 DAW 外掛即可使用。

---

## 授權條款（License）

本專案使用 [JUCE 8](https://juce.com/) 框架（建置時由 CMake 自動下載，未內嵌於本倉庫中）。若以開源方式公開發佈且未持有 JUCE 商業授權，本專案原始碼依 **GNU Affero General Public License v3.0 (AGPL-3.0)** 授權發佈。

