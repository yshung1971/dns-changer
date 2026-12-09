# DNS Changer (Windows 超輕量本機 DNS 切換工具)

[English](README.en.md) | **繁體中文**

一個專門切換本機 DNS 的極致輕量原生 Windows 應用程式。

## 特點與優勢

- **極小檔案體積**：目前建置的執行檔約 **40 KB**。不使用 Electron、.NET 或 WebView2，以純 C 搭配 Win32 原生 API 開發。
- **背景常駐系統匣 (System Tray)**：點擊視窗右上角關閉（`X`）或縮小按鈕時，自動隱藏並常駐於 Windows 工作列右下角圖示區。
- **About 對話框**：點擊視窗左上角圖示開啟 system menu，可查看 app icon、名稱、版本與建置日期。
- **系統匣快速選單**：右鍵點擊工作列圖示可直接快速切換 DNS 清單、一鍵還原 DHCP、查看 About 或退出程式。
- **完整的 DNS CRUD**：
  - 每個項目包含：**名稱 (Name)**、**主要 DNS (Primary DNS)**、**次要 DNS (Secondary DNS，選填)**。
  - 支援新增 (Add)、編輯 (Edit)、刪除 (Delete)。
  - 雙擊清單項目或選取後點擊「套用 DNS」即可立刻生效。
- 預設設定檔包含 Cloudflare 與 Google Public DNS，也可自行新增其他 DNS。
- **網卡偵測與切換**：自動辨識本機作用中的網路介面卡（如 Wi-Fi、乙太網路），亦可下拉自行切換目標網卡。
- **設定檔自動持久化**：設定會自動儲存於同一目錄下的 `dns_changer.ini`，隨身攜帶（Portable）。
- **內嵌 UAC 管理員要求**：修改 Windows 網路卡組態需管理員權限，程式內嵌 Manifest，啟動即取得必要權限。

---

## 建置環境需求

本專案使用 Zig 從 Linux 交叉編譯 Windows x86_64 PE 執行檔。

| 需求 | 說明 |
| --- | --- |
| 作業系統 | Linux x86_64，或 Windows 上的 WSL2 Debian x86_64 |
| Shell | Bash 5.x |
| 編譯器 | Zig **0.14.0**（目前實測版本），需支援 `zig rc` 與 `zig cc` |
| Zig 位置 | `~/.local/bin/zig`，或可從 `PATH` 找到 `zig` |
| 基本工具 | `dirname`、`ls` 等標準 Unix 工具 |
| 不需要 | Visual Studio、Windows SDK、.NET SDK 或 Node.js |

`build.sh` 會先嘗試 `$HOME/.local/bin/zig`，找不到時再使用 `PATH` 中的 `zig`。

## 在 Linux / WSL 上建置 (Cross-compile)

```bash
# 確認 Zig 可用
zig version

# 執行一鍵編譯腳本
./build.sh
```

建置成功後會產出：

- `dns-changer.exe`：Windows x86_64 GUI 執行檔，目前約 40 KB。
- `res/resource.obj`：由 `zig rc` 產生的 Windows resource 中間檔。

建置不需要管理員權限；套用 DNS 設定時才需要以 Windows 管理員權限執行。

---

## Windows 使用方式

1. 將產出的 `dns-changer.exe` 複製到 Windows 任何目錄中。
2. 雙擊執行 `dns-changer.exe`。
3. **切換 DNS**：
   - 在介面清單中選取 DNS 項目，點擊「套用 DNS」（或直接雙擊清單項目）。
   - 若要還原由路由器自動分配，點擊「DHCP 自動」。
4. **常駐運作**：
   - 點擊視窗右上角的 `X` 關閉，視窗將隱藏到右下角工作列小圖示中。
   - 右鍵點擊系統匣小圖示，即可隨時快速切換 DNS。
   - 左鍵點擊或雙擊小圖示可隨時重新開啟主介面。
   - 在右鍵選單中點擊「完全結束」即可徹底關閉程式。
