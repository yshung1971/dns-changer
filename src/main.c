#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include "about.h"
#include "config.h"
#include "dns_engine.h"
#include "resource.h"
#include "tray.h"

// UI Control IDs
#define IDC_LISTVIEW      101
#define IDC_BTN_ADD       102
#define IDC_BTN_EDIT      103
#define IDC_BTN_DELETE    104
#define IDC_BTN_APPLY     105
#define IDC_BTN_DHCP      106
#define IDC_BTN_FLUSH     107
#define IDC_COMBO_ADAPTER 108
#define IDC_STATIC_STATUS 109

// Dialog Control IDs
#define IDC_EDIT_NAME     301
#define IDC_EDIT_PRIMARY  302
#define IDC_EDIT_SEC      303

// System menu command IDs
#define IDM_ABOUT         0x9000

// Global variables

static HINSTANCE g_hInstance = NULL;
static HWND g_hMainWnd = NULL;
static HWND g_hListView = NULL;
static HWND g_hComboAdapter = NULL;
static HWND g_hStatus = NULL;
static AdapterList g_adapters;

static void trim_working_set(void) {
    // Trim working set to immediately drop RAM footprint to ~1-2 MB
    SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
}

static void update_status(const char* msg) {

    if (g_hStatus) {
        SetWindowTextA(g_hStatus, msg);
    }
}

static void refresh_adapter_list(void) {
    SendMessage(g_hComboAdapter, CB_RESETCONTENT, 0, 0);
    dns_get_adapters(&g_adapters);

    int select_idx = 0;
    for (int i = 0; i < g_adapters.count; i++) {
        char item_display[160];
        snprintf(item_display, sizeof(item_display), "%s %s", 
                 g_adapters.adapters[i].name, 
                 g_adapters.adapters[i].is_up ? "(Connected)" : "(Disconnected)");
        SendMessageA(g_hComboAdapter, CB_ADDSTRING, 0, (LPARAM)item_display);

        // Match previously saved adapter
        if (strlen(g_config.selected_adapter) > 0 &&
            strcmp(g_config.selected_adapter, g_adapters.adapters[i].name) == 0) {
            select_idx = i;
        } else if (strlen(g_config.selected_adapter) == 0 && g_adapters.adapters[i].is_up && select_idx == 0) {
            // Auto choose first active adapter
            select_idx = i;
        }
    }

    if (g_adapters.count > 0) {
        SendMessage(g_hComboAdapter, CB_SETCURSEL, select_idx, 0);
        strncpy(g_config.selected_adapter, g_adapters.adapters[select_idx].name, sizeof(g_config.selected_adapter) - 1);
    }
}

static const char* get_current_adapter_name(void) {
    int cur = (int)SendMessage(g_hComboAdapter, CB_GETCURSEL, 0, 0);
    if (cur >= 0 && cur < g_adapters.count) {
        return g_adapters.adapters[cur].name;
    }
    return NULL;
}

static void refresh_listview(void) {
    ListView_DeleteAllItems(g_hListView);

    for (int i = 0; i < g_config.count; i++) {
        LVITEMA lvi;
        ZeroMemory(&lvi, sizeof(lvi));
        lvi.mask = LVIF_TEXT;
        lvi.iItem = i;
        lvi.iSubItem = 0;

        char name_buf[128];
        if (i == g_config.active_index) {
            snprintf(name_buf, sizeof(name_buf), "[*] %s", g_config.entries[i].name);
        } else {
            snprintf(name_buf, sizeof(name_buf), "    %s", g_config.entries[i].name);
        }
        lvi.pszText = name_buf;
        ListView_InsertItem(g_hListView, &lvi);

        ListView_SetItemText(g_hListView, i, 1, g_config.entries[i].primary_dns);
        ListView_SetItemText(g_hListView, i, 2, g_config.entries[i].secondary_dns);
    }
}

static void apply_selected_dns(int index) {
    const char* adapter = get_current_adapter_name();
    if (!adapter) {
        MessageBoxA(g_hMainWnd, "Please select a valid network adapter first!", "Notice", MB_ICONWARNING);
        return;
    }
    if (index < 0 || index >= g_config.count) return;

    DnsEntry* entry = &g_config.entries[index];
    char status_msg[256];
    snprintf(status_msg, sizeof(status_msg), "Applying [%s] to %s...", entry->name, adapter);
    update_status(status_msg);

    int ok = dns_apply(adapter, entry->primary_dns, entry->secondary_dns);
    if (ok) {
        g_config.active_index = index;
        config_save();
        refresh_listview();
        snprintf(status_msg, sizeof(status_msg), "Applied successfully: %s (%s)", entry->name, entry->primary_dns);
        update_status(status_msg);

        char tray_tip[128];
        snprintf(tray_tip, sizeof(tray_tip), "DNS: %s (%s)", entry->name, entry->primary_dns);
        tray_update_tooltip(tray_tip);
    } else {
        update_status("Failed to apply DNS! Please run as Administrator.");
        MessageBoxA(g_hMainWnd, "Failed to apply DNS! Please ensure you have Administrator privileges.", "Error", MB_ICONERROR);
    }
}

static void apply_dhcp(void) {
    const char* adapter = get_current_adapter_name();
    if (!adapter) {
        MessageBoxA(g_hMainWnd, "Please select a valid network adapter first!", "Notice", MB_ICONWARNING);
        return;
    }

    update_status("Resetting to DHCP (Automatic)...");
    int ok = dns_set_dhcp(adapter);
    if (ok) {
        g_config.active_index = -1;
        config_save();
        refresh_listview();
        update_status("Reset to automatic DNS (DHCP) successfully.");
        tray_update_tooltip("DNS: Automatic (DHCP)");
    } else {
        update_status("Failed to reset DHCP! Please run as Administrator.");
        MessageBoxA(g_hMainWnd, "Failed to reset DHCP! Please ensure you have Administrator privileges.", "Error", MB_ICONERROR);
    }
}

// Dialog for Add / Edit DNS Entry
typedef struct {
    int is_edit;
    int edit_index;
} EntryDlgContext;

static INT_PTR CALLBACK EntryDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    static EntryDlgContext* s_ctx = NULL;

    switch (msg) {
        case WM_INITDIALOG: {
            s_ctx = (EntryDlgContext*)lParam;

            if (s_ctx && s_ctx->is_edit && s_ctx->edit_index >= 0 && s_ctx->edit_index < g_config.count) {
                SetWindowTextA(hDlg, "Edit DNS Entry");
                SetDlgItemTextA(hDlg, IDC_EDIT_NAME, g_config.entries[s_ctx->edit_index].name);
                SetDlgItemTextA(hDlg, IDC_EDIT_PRIMARY, g_config.entries[s_ctx->edit_index].primary_dns);
                SetDlgItemTextA(hDlg, IDC_EDIT_SEC, g_config.entries[s_ctx->edit_index].secondary_dns);
            } else {
                SetWindowTextA(hDlg, "Add DNS Entry");
            }
            return TRUE;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDOK) {
                char name[MAX_NAME_LEN] = {0};
                char primary[MAX_IP_LEN] = {0};
                char secondary[MAX_IP_LEN] = {0};

                GetDlgItemTextA(hDlg, IDC_EDIT_NAME, name, sizeof(name));
                GetDlgItemTextA(hDlg, IDC_EDIT_PRIMARY, primary, sizeof(primary));
                GetDlgItemTextA(hDlg, IDC_EDIT_SEC, secondary, sizeof(secondary));

                if (strlen(name) == 0 || strlen(primary) == 0) {
                    MessageBoxA(hDlg, "Name and Primary DNS are required!", "Notice", MB_ICONWARNING);
                    return TRUE;
                }

                if (s_ctx && s_ctx->is_edit) {
                    config_update_entry(s_ctx->edit_index, name, primary, secondary);
                } else {
                    config_add_entry(name, primary, secondary);
                }
                EndDialog(hDlg, IDOK);
                return TRUE;
            } else if (id == IDCANCEL) {
                EndDialog(hDlg, IDCANCEL);
                return TRUE;
            }
            break;
        }

        case WM_CLOSE: {
            EndDialog(hDlg, IDCANCEL);
            return TRUE;
        }
    }
    return FALSE;
}

static void show_entry_dialog(HWND hParent, int is_edit, int edit_index) {
    EntryDlgContext ctx;
    ctx.is_edit = is_edit;
    ctx.edit_index = edit_index;

    // Use native DialogBoxParamA with precompiled Dialog Template
    DialogBoxParamA(
        g_hInstance,
        MAKEINTRESOURCEA(IDD_ENTRY_DIALOG),
        hParent,
        EntryDlgProc,
        (LPARAM)&ctx
    );

    refresh_listview();
}

static LRESULT CALLBACK MainWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            // Set window icon (both big and small)
            HICON hIcon = LoadIcon(g_hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
            if (hIcon) {
                SendMessage(hWnd, WM_SETICON, ICON_BIG, (LPARAM)hIcon);
                SendMessage(hWnd, WM_SETICON, ICON_SMALL, (LPARAM)hIcon);
            }

            HMENU hSystemMenu = GetSystemMenu(hWnd, FALSE);
            if (hSystemMenu) {
                AppendMenuA(hSystemMenu, MF_SEPARATOR, 0, NULL);
                AppendMenuA(hSystemMenu, MF_STRING, IDM_ABOUT, "About DNS Changer...");
            }

            HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);


            // Network Adapter Label & ComboBox
            HWND hLblAdapter = CreateWindowA("STATIC", "Network Adapter:", WS_VISIBLE | WS_CHILD, 15, 15, 115, 20, hWnd, NULL, g_hInstance, NULL);
            SendMessage(hLblAdapter, WM_SETFONT, (WPARAM)hFont, TRUE);

            g_hComboAdapter = CreateWindowA("COMBOBOX", "", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL, 135, 12, 335, 160, hWnd, (HMENU)IDC_COMBO_ADAPTER, g_hInstance, NULL);
            SendMessage(g_hComboAdapter, WM_SETFONT, (WPARAM)hFont, TRUE);

            // ListView for DNS Entries
            g_hListView = CreateWindowExA(0, WC_LISTVIEWA, "", WS_VISIBLE | WS_CHILD | WS_BORDER | LVS_REPORT | LVS_SINGLESEL, 15, 45, 455, 230, hWnd, (HMENU)IDC_LISTVIEW, g_hInstance, NULL);
            SendMessage(g_hListView, WM_SETFONT, (WPARAM)hFont, TRUE);
            ListView_SetExtendedListViewStyle(g_hListView, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

            LVCOLUMNA lvc;
            ZeroMemory(&lvc, sizeof(lvc));
            lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;

            lvc.iSubItem = 0;
            lvc.pszText = "DNS Name";
            lvc.cx = 175;
            ListView_InsertColumn(g_hListView, 0, &lvc);

            lvc.iSubItem = 1;
            lvc.pszText = "Primary DNS";
            lvc.cx = 135;
            ListView_InsertColumn(g_hListView, 1, &lvc);

            lvc.iSubItem = 2;
            lvc.pszText = "Secondary DNS";
            lvc.cx = 135;
            ListView_InsertColumn(g_hListView, 2, &lvc);

            // CRUD Buttons
            HWND btnAdd = CreateWindowA("BUTTON", "Add", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, 15, 285, 80, 28, hWnd, (HMENU)IDC_BTN_ADD, g_hInstance, NULL);
            HWND btnEdit = CreateWindowA("BUTTON", "Edit", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, 100, 285, 80, 28, hWnd, (HMENU)IDC_BTN_EDIT, g_hInstance, NULL);
            HWND btnDel = CreateWindowA("BUTTON", "Delete", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, 185, 285, 80, 28, hWnd, (HMENU)IDC_BTN_DELETE, g_hInstance, NULL);

            HWND btnApply = CreateWindowA("BUTTON", "Apply DNS", WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON, 275, 285, 95, 28, hWnd, (HMENU)IDC_BTN_APPLY, g_hInstance, NULL);
            HWND btnDhcp = CreateWindowA("BUTTON", "DHCP (Auto)", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, 375, 285, 95, 28, hWnd, (HMENU)IDC_BTN_DHCP, g_hInstance, NULL);

            SendMessage(btnAdd, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessage(btnEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessage(btnDel, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessage(btnApply, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessage(btnDhcp, WM_SETFONT, (WPARAM)hFont, TRUE);

            // Status bar
            g_hStatus = CreateWindowA("STATIC", "Ready. Closing window minimizes to system tray.", WS_VISIBLE | WS_CHILD | SS_LEFT, 15, 322, 455, 20, hWnd, (HMENU)IDC_STATIC_STATUS, g_hInstance, NULL);
            SendMessage(g_hStatus, WM_SETFONT, (WPARAM)hFont, TRUE);

            // Initialize data
            refresh_adapter_list();
            refresh_listview();
            tray_init(hWnd, g_hInstance);
            return 0;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);

            if (id == IDC_COMBO_ADAPTER && code == CBN_SELCHANGE) {
                const char* cur_adp = get_current_adapter_name();
                if (cur_adp) {
                    strncpy(g_config.selected_adapter, cur_adp, sizeof(g_config.selected_adapter) - 1);
                    config_save();
                }
            } else if (id == IDC_BTN_ADD) {
                show_entry_dialog(hWnd, 0, -1);
            } else if (id == IDC_BTN_EDIT) {
                int selected = ListView_GetNextItem(g_hListView, -1, LVNI_SELECTED);
                if (selected >= 0) {
                    show_entry_dialog(hWnd, 1, selected);
                } else {
                    MessageBoxA(hWnd, "Please select an item to edit first!", "Notice", MB_ICONINFORMATION);
                }
            } else if (id == IDC_BTN_DELETE) {
                int selected = ListView_GetNextItem(g_hListView, -1, LVNI_SELECTED);
                if (selected >= 0) {
                    char msg_buf[256];
                    snprintf(msg_buf, sizeof(msg_buf), "Are you sure you want to delete [%s]?", g_config.entries[selected].name);
                    if (MessageBoxA(hWnd, msg_buf, "Confirm Delete", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                        config_delete_entry(selected);
                        refresh_listview();
                    }
                } else {
                    MessageBoxA(hWnd, "Please select an item to delete first!", "Notice", MB_ICONINFORMATION);
                }
            } else if (id == IDC_BTN_APPLY) {
                int selected = ListView_GetNextItem(g_hListView, -1, LVNI_SELECTED);
                if (selected >= 0) {
                    apply_selected_dns(selected);
                } else {
                    MessageBoxA(hWnd, "Please select a DNS entry from the list to apply!", "Notice", MB_ICONINFORMATION);
                }
            } else if (id == IDC_BTN_DHCP) {
                apply_dhcp();
            } else if (id == ID_TRAY_OPEN) {
                ShowWindow(hWnd, SW_RESTORE);
                SetForegroundWindow(hWnd);
            } else if (id == ID_TRAY_ABOUT) {
                about_show(hWnd, g_hInstance);
                if (!IsWindowVisible(hWnd)) {
                    trim_working_set();
                }
            } else if (id == ID_TRAY_EXIT) {
                tray_remove();
                DestroyWindow(hWnd);
            } else if (id == ID_TRAY_SET_DHCP) {
                apply_dhcp();
                if (!IsWindowVisible(hWnd)) {
                    trim_working_set();
                }
            } else if (id >= ID_TRAY_DNS_BASE && id < ID_TRAY_DNS_BASE + MAX_DNS_ENTRIES) {
                int idx = id - ID_TRAY_DNS_BASE;
                apply_selected_dns(idx);
                if (!IsWindowVisible(hWnd)) {
                    trim_working_set();
                }
            }
            return 0;

        }

        case WM_NOTIFY: {
            LPNMHDR nm = (LPNMHDR)lParam;
            if (nm->idFrom == IDC_LISTVIEW && nm->code == NM_DBLCLK) {
                // Double click item to apply directly
                int selected = ListView_GetNextItem(g_hListView, -1, LVNI_SELECTED);
                if (selected >= 0) {
                    apply_selected_dns(selected);
                }
            }
            break;
        }

        case WM_TRAYICON: {
            if (lParam == WM_RBUTTONUP) {
                tray_show_menu(hWnd);
            } else if (lParam == WM_LBUTTONDBLCLK || lParam == WM_LBUTTONUP) {
                ShowWindow(hWnd, SW_RESTORE);
                SetForegroundWindow(hWnd);
            }
            return 0;
        }

        case WM_SYSCOMMAND: {
            UINT command = (UINT)wParam & 0xFFF0;
            if (command == IDM_ABOUT) {
                about_show(hWnd, g_hInstance);
                return 0;
            }
            if (command == SC_MINIMIZE) {
                ShowWindow(hWnd, SW_HIDE);
                trim_working_set();
                return 0;
            }
            break;
        }

        case WM_CLOSE: {
            ShowWindow(hWnd, SW_HIDE);
            trim_working_set();
            return 0;
        }


        case WM_DESTROY: {
            tray_remove();
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Single instance check via named Mutex
    HANDLE hMutex = CreateMutexA(NULL, TRUE, "Local\\DnsChanger_SingleInstance_Mutex");
    if (hMutex != NULL && GetLastError() == ERROR_ALREADY_EXISTS) {
        // Find existing instance window and bring it to front
        HWND hExistingWnd = FindWindowA("DnsChangerMainWindowClass", "DNS Changer");
        if (hExistingWnd) {
            // Restore if minimized or hidden in tray
            ShowWindow(hExistingWnd, SW_SHOW);
            ShowWindow(hExistingWnd, SW_RESTORE);
            SetForegroundWindow(hExistingWnd);
        }
        CloseHandle(hMutex);
        return 0;
    }

    g_hInstance = hInstance;
    InitCommonControls();

    config_load();

    // Register Window Class
    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "DnsChangerMainWindowClass";
    wc.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
    if (!wc.hIcon) {
        wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    }


    if (!RegisterClassA(&wc)) {
        MessageBoxA(NULL, "Window class registration failed!", "Error", MB_ICONERROR);
        return 1;
    }

    // Fixed size window
    RECT rc = {0, 0, 485, 350};
    AdjustWindowRect(&rc, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);

    int winWidth = rc.right - rc.left;
    int winHeight = rc.bottom - rc.top;
    int posX = (GetSystemMetrics(SM_CXSCREEN) - winWidth) / 2;
    int posY = (GetSystemMetrics(SM_CYSCREEN) - winHeight) / 2;

    g_hMainWnd = CreateWindowExA(
        0,
        wc.lpszClassName,
        "DNS Changer",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        posX, posY, winWidth, winHeight,
        NULL, NULL, hInstance, NULL
    );

    if (!g_hMainWnd) {
        MessageBoxA(NULL, "Failed to create window!", "Error", MB_ICONERROR);
        return 1;
    }

    ShowWindow(g_hMainWnd, nCmdShow);
    UpdateWindow(g_hMainWnd);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    if (hMutex) {
        ReleaseMutex(hMutex);
        CloseHandle(hMutex);
    }

    return (int)msg.wParam;
}
