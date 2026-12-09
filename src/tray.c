#include "tray.h"
#include "config.h"
#include <shellapi.h>
#include <stdio.h>

static NOTIFYICONDATAA g_nid;
static HWND g_hMainWnd = NULL;

void tray_init(HWND hWnd, HINSTANCE hInstance) {
    g_hMainWnd = hWnd;
    ZeroMemory(&g_nid, sizeof(NOTIFYICONDATAA));
    g_nid.cbSize = sizeof(NOTIFYICONDATAA);
    g_nid.hWnd = hWnd;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAYICON;

    // Load custom application icon
    g_nid.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
    if (!g_nid.hIcon) {
        g_nid.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    }
    strncpy(g_nid.szTip, "DNS Changer", sizeof(g_nid.szTip) - 1);

    Shell_NotifyIconA(NIM_ADD, &g_nid);
}


void tray_remove(void) {
    Shell_NotifyIconA(NIM_DELETE, &g_nid);
}

void tray_update_tooltip(const char* text) {
    if (text) {
        strncpy(g_nid.szTip, text, sizeof(g_nid.szTip) - 1);
        Shell_NotifyIconA(NIM_MODIFY, &g_nid);
    }
}

void tray_show_menu(HWND hWnd) {
    POINT pt;
    GetCursorPos(&pt);

    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) return;

    // Header info
    AppendMenuA(hMenu, MF_STRING | MF_GRAYED, 0, "=== Switch DNS ===");
    AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);

    // List DNS entries
    for (int i = 0; i < g_config.count; i++) {
        UINT flags = MF_STRING;
        if (i == g_config.active_index) {
            flags |= MF_CHECKED;
        }
        char item_text[128];
        snprintf(item_text, sizeof(item_text), "%s (%s)", g_config.entries[i].name, g_config.entries[i].primary_dns);
        AppendMenuA(hMenu, flags, ID_TRAY_DNS_BASE + i, item_text);
    }

    AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);

    // Reset to DHCP
    UINT dhcp_flags = MF_STRING;
    if (g_config.active_index == -1) {
        dhcp_flags |= MF_CHECKED;
    }
    AppendMenuA(hMenu, dhcp_flags, ID_TRAY_SET_DHCP, "Obtain Automatically (DHCP)");

    AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuA(hMenu, MF_STRING, ID_TRAY_OPEN, "Open Window (&Open)");
    AppendMenuA(hMenu, MF_STRING, ID_TRAY_ABOUT, "About DNS Changer...");
    AppendMenuA(hMenu, MF_STRING, ID_TRAY_EXIT, "Exit (&Exit)");

    // Bring window to foreground to ensure menu dismisses properly
    SetForegroundWindow(hWnd);
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_LEFTALIGN, pt.x, pt.y, 0, hWnd, NULL);
    PostMessage(hWnd, WM_NULL, 0, 0);

    DestroyMenu(hMenu);

    // Yield CPU time slice to let Windows handle menu dismissal completely, then trim working set
    if (!IsWindowVisible(hWnd)) {
        Sleep(50);
        SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
    }
}


