#include "about.h"
#include "resource.h"
#include "version.h"

#include <stdio.h>

static INT_PTR CALLBACK AboutDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    (void)lParam;

    switch (msg) {
        case WM_INITDIALOG: {
            char version_text[64];
            char date_text[64];

            snprintf(version_text, sizeof(version_text), "Version %s", DNS_CHANGER_VERSION);
            snprintf(date_text, sizeof(date_text), "Build date: %s", DNS_CHANGER_BUILD_DATE);

            SetDlgItemTextA(hDlg, IDC_ABOUT_VERSION, version_text);
            SetDlgItemTextA(hDlg, IDC_ABOUT_BUILD_DATE, date_text);

            HICON icon = LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_APP_ICON));
            if (icon) {
                SendMessageA(hDlg, WM_SETICON, ICON_SMALL, (LPARAM)icon);
            }
            return FALSE;
        }

        case WM_COMMAND:
            if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
                EndDialog(hDlg, LOWORD(wParam));
                return TRUE;
            }
            break;

        case WM_CLOSE:
            EndDialog(hDlg, IDCANCEL);
            return TRUE;
    }

    return FALSE;
}

void about_show(HWND owner, HINSTANCE instance) {
    DialogBoxParamA(
        instance,
        MAKEINTRESOURCEA(IDD_ABOUT_DIALOG),
        owner,
        AboutDlgProc,
        0
    );
}
