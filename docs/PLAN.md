# Windows 原生超輕量 DNS 切換工具實作計畫 (DNS Changer)

## 目標與背景
使用者需要一個專門切換本機 DNS 的 Windows 視窗應用程式：
1. **極致輕量**：執行檔越小越好（預期大小只有 **幾十 KB 到一百多 KB**），不打包肥大的運行庫（無需 .NET Runtime、Electron、Webview2 等），採用純 **C + Windows Win32 API** 開發。
2. **Linux 開發與一鍵編譯**：在 Linux 環境透過隨選獨立的交叉編譯器（已就緒於 `~/.local/bin/zig`）直接編譯出原生 Windows PE 64 位元執行檔（`.exe`）。
3. **系統匣 (System Tray / 托盤) 常駐**：
   - 點擊右上角關閉按鈕（`X`）時，視窗不退出，而是自動隱藏並常駐於 Windows 工作列右下角托盤區（Notification Area）。
   - 托盤小圖示支援左鍵點擊/雙擊喚醒視窗、右鍵彈出選單（「快速切換 DNS 清單」、「開啟設定視窗」、「重設回 DHCP 自動取得」、「退出」）。
4. **DNS 項目 CRUD**：
   - 每個設定包含：**名稱 (Name)**、**主要 DNS (Primary DNS)**、**次要 DNS (Secondary DNS，可選)**。
   - 支援新增 (Add)、編輯 (Edit)、刪除 (Delete)。
   - 提供開箱即用的常見 DNS 預設組態（如 Google DNS `8.8.8.8` / `8.8.4.4`、Cloudflare `1.1.1.1` / `1.0.0.1`、Quad9 `9.9.9.9` / `149.112.112.112`）。
5. **本機網卡切換功能**：
   - 呼叫 Windows 內建高效率網路組態 API 或 netsh，可切換指定活躍網卡（如乙太網路、Wi-Fi）的 DNS 或還原為 DHCP 自動獲取。

---

## 架構設計

```mermaid
flowchart TD
    subgraph UI ["Win32 原生 UI (極致微型 30~80KB)"]
        MainWnd["主視窗 (ListView, Buttons, Edit)"]
        Tray["系統匣 (Shell_NotifyIcon)"]
        TrayMenu["托盤右鍵選單 (快速切換/還原/退出)"]
    end

    subgraph Core ["核心邏輯"]
        Config["設定管理 (JSON/INI 輕量持久化存於 exe 同目錄)"]
        DnsMgr["DNS 引擎 (Windows netsh / IP Helper)"]
    end

    MainWnd -->|點擊關閉 X| Tray
    Tray -->|右鍵選擇 DNS| DnsMgr
    Tray -->|右鍵還原 DHCP| DnsMgr
    Tray -->|左鍵雙擊| MainWnd
    MainWnd -->|CRUD 操作| Config
    MainWnd -->|立即套用| DnsMgr
```

### 關鍵功能特點
1. **極簡零依賴**：
   - 呼叫原生 `user32.dll`、`shell32.dll`、`comctl32.dll`，完全使用 Windows 系統自帶 DLL。
   - 執行檔僅需複製即可執行（綠色便攜免安裝 Portable）。
2. **設定持久化**：
   - 設定儲存於本機 JSON 或 INI 格式（例如 `dns_changer.ini` / `dns_changer.json`），方便讀寫與手動備份。
3. **管理員權限說明**：
   - Windows 修改本機 DNS 必須具備管理員權限。
   - 程式可自動嵌入 UAC 清單（`requireAdministrator`）或在執行時提示/自我提升權限，確保修改 DNS 正常生效。

---

## 專案結構規劃

```
dns-changer/
├── build.sh            # 一鍵編譯腳本 (使用 zig cc 產出 dns-changer.exe)
├── Makefile            # 建置工具
├── src/
│   ├── main.c          # WinMain 入口、訊息循環與主視窗
│   ├── tray.c          # 托盤圖示與右鍵快速選單管理 (Shell_NotifyIcon)
│   ├── tray.h
│   ├── dns_engine.c    # 網卡列舉與 DNS 套用/重設核心邏輯
│   ├── dns_engine.h
│   ├── config.c        # DNS Entries 讀寫 (INI/JSON 存取)
│   ├── config.h
│   └── resource.rc     # 內嵌應用程式圖示 (Icon) 與 UAC Manifest
└── README.md           # 使用說明與快速建置手冊
```

---

## 驗證計畫

### 1. 編譯驗證
- 在 Linux WSL 終端執行 `./build.sh`。
- 確認產出 `dns-changer.exe`，檢查二進制格式（PE32+ executable x86-64 GUI），確認檔案體積（目標 < 150KB）。

### 2. Windows 執行與 UI 測試
- 雙擊開啟 `dns-changer.exe`，驗證主視窗介面與預設 DNS 項目清單。
- 測試新增、編輯、刪除 DNS 項目（Primary/Secondary），確認關閉重新開啟後設定保持完整。
- 測試點擊右上角「X」關閉按鈕，驗證視窗隱藏且右下角系統匣常駐圖示顯示正常。
- 測試系統匣右鍵選單：「切換 DNS」、「還原 DHCP」、「開啟主介面」、「退出」。
- 測試 DNS 套用後，在 Windows 終端執行 `nslookup` 或 `ipconfig /all` 驗證 DNS 設定切換成功。

---

## 請您審閱與確認
請確認上述架構與功能規劃是否符合您的需求，確認無誤後請點擊 Proceed 或回覆確認，我們將立即為您實現程式碼並完成編譯！
