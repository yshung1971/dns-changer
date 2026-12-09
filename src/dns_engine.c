#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <stdio.h>
#include <stdlib.h>
#include "dns_engine.h"


static void run_silent_cmd(const char* cmd) {
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags |= STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    ZeroMemory(&pi, sizeof(pi));

    char cmd_buf[1024];
    strncpy(cmd_buf, cmd, sizeof(cmd_buf) - 1);
    cmd_buf[sizeof(cmd_buf) - 1] = '\0';

    if (CreateProcessA(NULL, cmd_buf, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        WaitForSingleObject(pi.hProcess, 8000);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
}

int dns_get_adapters(AdapterList* list) {
    if (!list) return 0;
    list->count = 0;

    ULONG outBufLen = 15000;
    PIP_ADAPTER_ADDRESSES pAddresses = (IP_ADAPTER_ADDRESSES*)malloc(outBufLen);
    if (!pAddresses) return 0;

    DWORD dwRetVal = GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_INCLUDE_PREFIX, NULL, pAddresses, &outBufLen);
    if (dwRetVal == ERROR_BUFFER_OVERFLOW) {
        free(pAddresses);
        pAddresses = (IP_ADAPTER_ADDRESSES*)malloc(outBufLen);
        if (!pAddresses) return 0;
        dwRetVal = GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_INCLUDE_PREFIX, NULL, pAddresses, &outBufLen);
    }

    if (dwRetVal == NO_ERROR) {
        PIP_ADAPTER_ADDRESSES pCurrAddresses = pAddresses;
        while (pCurrAddresses && list->count < MAX_ADAPTERS) {
            // Ignore loopback and software tunnel
            if (pCurrAddresses->IfType != IF_TYPE_SOFTWARE_LOOPBACK &&
                pCurrAddresses->IfType != IF_TYPE_TUNNEL) {

                NetAdapterInfo* info = &list->adapters[list->count];
                WideCharToMultiByte(CP_ACP, 0, pCurrAddresses->FriendlyName, -1, info->name, sizeof(info->name), NULL, NULL);
                WideCharToMultiByte(CP_ACP, 0, pCurrAddresses->Description, -1, info->desc, sizeof(info->desc), NULL, NULL);
                info->is_up = (pCurrAddresses->OperStatus == IfOperStatusUp);
                list->count++;
            }
            pCurrAddresses = pCurrAddresses->Next;
        }
    }

    if (pAddresses) {
        free(pAddresses);
    }
    return list->count;
}

int dns_apply(const char* adapter_name, const char* primary_dns, const char* secondary_dns) {
    if (!adapter_name || strlen(adapter_name) == 0 || !primary_dns || strlen(primary_dns) == 0) {
        return 0;
    }

    char cmd[1024];
    // 1. Set Primary DNS:
    // netsh interface ip set dns name="Adapter" static 1.1.1.1
    snprintf(cmd, sizeof(cmd), "netsh interface ip set dns name=\"%s\" static %s", adapter_name, primary_dns);
    run_silent_cmd(cmd);

    // 2. Set Secondary DNS if provided:
    // netsh interface ip add dns name="Adapter" 1.0.0.1 index=2
    if (secondary_dns && strlen(secondary_dns) > 0) {
        snprintf(cmd, sizeof(cmd), "netsh interface ip add dns name=\"%s\" %s index=2", adapter_name, secondary_dns);
        run_silent_cmd(cmd);
    }

    dns_flush_cache();
    return 1;
}

int dns_set_dhcp(const char* adapter_name) {
    if (!adapter_name || strlen(adapter_name) == 0) {
        return 0;
    }

    char cmd[1024];
    // netsh interface ip set dns name="Adapter" dhcp
    snprintf(cmd, sizeof(cmd), "netsh interface ip set dns name=\"%s\" dhcp", adapter_name);
    run_silent_cmd(cmd);

    dns_flush_cache();
    return 1;
}

int dns_flush_cache(void) {
    run_silent_cmd("ipconfig /flushdns");
    return 1;
}
