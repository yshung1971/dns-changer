#include "about.h"
#include "resource.h"
#include "version.h"

#include <stdio.h>

#define ABOUT_TITLE_FONT_PROP "DnsChangerAboutTitleFont"

static INT_PTR CALLBACK AboutDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    (void)lParam;

    switch (msg) {
        case WM_INITDIALOG: {
            char version_text[64];
            char date_text[64];

            snprintf(version_text, sizeof(version_text), "v%s", DNS_CHANGER_VERSION);
            snprintf(date_text, sizeof(date_text), "Build date: %s", DNS_CHANGER_BUILD_DATE);

            SetDlgItemTextA(hDlg, IDC_ABOUT_VERSION, version_text);
            SetDlgItemTextA(hDlg, IDC_ABOUT_BUILD_DATE, date_text);

            LOGFONTA title_font_info;
            HFONT base_font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
            if (GetObjectA(base_font, sizeof(title_font_info), &title_font_info)) {
                HDC hdc = GetDC(hDlg);
                title_font_info.lfHeight = -MulDiv(11, GetDeviceCaps(hdc, LOGPIXELSY), 72);
                title_font_info.lfWeight = FW_BOLD;
                title_font_info.lfQuality = CLEARTYPE_QUALITY;
                ReleaseDC(hDlg, hdc);

                HFONT title_font = CreateFontIndirectA(&title_font_info);
                if (title_font) {
                    SetPropA(hDlg, ABOUT_TITLE_FONT_PROP, title_font);
                    SendDlgItemMessageA(hDlg, IDC_ABOUT_NAME, WM_SETFONT, (WPARAM)title_font, TRUE);
                }
            }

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

        case WM_DESTROY: {
            HFONT title_font = (HFONT)RemovePropA(hDlg, ABOUT_TITLE_FONT_PROP);
            if (title_font) {
                DeleteObject(title_font);
            }
            return TRUE;
        }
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
