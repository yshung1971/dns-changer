#ifndef TRAY_H
#define TRAY_H

#include <windows.h>
#include "resource.h"

#define WM_TRAYICON (WM_USER + 100)

// Menu Command IDs

#define ID_TRAY_OPEN          2001
#define ID_TRAY_EXIT          2002
#define ID_TRAY_SET_DHCP      2003
#define ID_TRAY_ABOUT         2004
#define ID_TRAY_DNS_BASE      3000 // 3000 to 3064 for DNS entries

void tray_init(HWND hWnd, HINSTANCE hInstance);
void tray_remove(void);
void tray_show_menu(HWND hWnd);
void tray_update_tooltip(const char* text);


#endif // TRAY_H
