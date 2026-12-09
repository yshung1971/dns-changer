#include "config.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

AppConfig g_config;

static void get_ini_path(char* path, size_t max_size) {
    GetModuleFileNameA(NULL, path, (DWORD)max_size);
    char* last_slash = strrchr(path, '\\');
    if (last_slash) {
        *(last_slash + 1) = '\0';
    }
    strncat(path, "dns_changer.ini", max_size - strlen(path) - 1);
}

static char* trim_str(char* str) {
    while (*str == ' ' || *str == '\t' || *str == '\r' || *str == '\n') str++;
    if (*str == 0) return str;
    char* end = str + strlen(str) - 1;
    while (end > str && (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n')) {
        *end = 0;
        end--;
    }
    return str;
}

int config_save(void) {
    char ini_path[MAX_PATH];
    get_ini_path(ini_path, sizeof(ini_path));

    FILE* fp = fopen(ini_path, "w");
    if (!fp) {
        return 0;
    }

    fprintf(fp, "[General]\n");
    fprintf(fp, "Count=%d\n", g_config.count);
    fprintf(fp, "ActiveIndex=%d\n", g_config.active_index);
    fprintf(fp, "SelectedAdapter=%s\n\n", g_config.selected_adapter);

    for (int i = 0; i < g_config.count; i++) {
        fprintf(fp, "[DNS_%d]\n", i);
        fprintf(fp, "Name=%s\n", g_config.entries[i].name);
        fprintf(fp, "Primary=%s\n", g_config.entries[i].primary_dns);
        fprintf(fp, "Secondary=%s\n\n", g_config.entries[i].secondary_dns);
    }

    fclose(fp);
    return 1;
}

int config_load(void) {
    char ini_path[MAX_PATH];
    get_ini_path(ini_path, sizeof(ini_path));

    memset(&g_config, 0, sizeof(AppConfig));
    g_config.active_index = -1;

    FILE* fp = fopen(ini_path, "r");
    if (!fp) {
        return 0;
    }

    char line[512];
    char cur_section[64] = "";
    int cur_dns_idx = -1;

    while (fgets(line, sizeof(line), fp)) {
        char* p = trim_str(line);
        if (*p == ';' || *p == '#' || *p == '\0') {
            continue; // skip comments and empty lines
        }

        if (*p == '[') {
            char* end = strchr(p, ']');
            if (end) {
                *end = '\0';
                strncpy(cur_section, p + 1, sizeof(cur_section) - 1);
                cur_section[sizeof(cur_section) - 1] = '\0';

                if (strncmp(cur_section, "DNS_", 4) == 0) {
                    cur_dns_idx = atoi(cur_section + 4);
                    if (cur_dns_idx >= 0 && cur_dns_idx < MAX_DNS_ENTRIES) {
                        if (cur_dns_idx >= g_config.count) {
                            g_config.count = cur_dns_idx + 1;
                        }
                    }
                } else {
                    cur_dns_idx = -1;
                }
            }
        } else {
            char* eq = strchr(p, '=');
            if (eq) {
                *eq = '\0';
                char* key = trim_str(p);
                char* val = trim_str(eq + 1);

                if (strcmp(cur_section, "General") == 0) {
                    if (strcmp(key, "ActiveIndex") == 0) {
                        g_config.active_index = atoi(val);
                    } else if (strcmp(key, "SelectedAdapter") == 0) {
                        strncpy(g_config.selected_adapter, val, sizeof(g_config.selected_adapter) - 1);
                    } else if (strcmp(key, "Count") == 0) {
                        int c = atoi(val);
                        if (c > g_config.count && c <= MAX_DNS_ENTRIES) {
                            g_config.count = c;
                        }
                    }
                } else if (cur_dns_idx >= 0 && cur_dns_idx < MAX_DNS_ENTRIES) {
                    if (strcmp(key, "Name") == 0) {
                        strncpy(g_config.entries[cur_dns_idx].name, val, MAX_NAME_LEN - 1);
                    } else if (strcmp(key, "Primary") == 0) {
                        strncpy(g_config.entries[cur_dns_idx].primary_dns, val, MAX_IP_LEN - 1);
                    } else if (strcmp(key, "Secondary") == 0) {
                        strncpy(g_config.entries[cur_dns_idx].secondary_dns, val, MAX_IP_LEN - 1);
                    }
                }
            }
        }
    }

    fclose(fp);

    // Auto fix count if user added [DNS_x] without updating General.Count
    // Compact any empty entries
    int valid_count = 0;
    for (int i = 0; i < MAX_DNS_ENTRIES; i++) {
        if (strlen(g_config.entries[i].name) > 0 || strlen(g_config.entries[i].primary_dns) > 0) {
            if (i != valid_count) {
                g_config.entries[valid_count] = g_config.entries[i];
                memset(&g_config.entries[i], 0, sizeof(DnsEntry));
            }
            valid_count++;
        }
    }
    g_config.count = valid_count;

    return 1;
}

int config_add_entry(const char* name, const char* primary, const char* secondary) {
    if (g_config.count >= MAX_DNS_ENTRIES) return 0;
    int idx = g_config.count;
    strncpy(g_config.entries[idx].name, name ? name : "Custom DNS", MAX_NAME_LEN - 1);
    strncpy(g_config.entries[idx].primary_dns, primary ? primary : "", MAX_IP_LEN - 1);
    strncpy(g_config.entries[idx].secondary_dns, secondary ? secondary : "", MAX_IP_LEN - 1);
    g_config.count++;
    config_save();
    return 1;
}

int config_update_entry(int index, const char* name, const char* primary, const char* secondary) {
    if (index < 0 || index >= g_config.count) return 0;
    strncpy(g_config.entries[index].name, name ? name : "", MAX_NAME_LEN - 1);
    strncpy(g_config.entries[index].primary_dns, primary ? primary : "", MAX_IP_LEN - 1);
    strncpy(g_config.entries[index].secondary_dns, secondary ? secondary : "", MAX_IP_LEN - 1);
    config_save();
    return 1;
}

int config_delete_entry(int index) {
    if (index < 0 || index >= g_config.count) return 0;
    for (int i = index; i < g_config.count - 1; i++) {
        g_config.entries[i] = g_config.entries[i + 1];
    }
    g_config.count--;
    if (g_config.active_index == index) {
        g_config.active_index = -1;
    } else if (g_config.active_index > index) {
        g_config.active_index--;
    }
    config_save();
    return 1;
}
