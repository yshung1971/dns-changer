#ifndef CONFIG_H
#define CONFIG_H

#define MAX_DNS_ENTRIES 64
#define MAX_NAME_LEN 64
#define MAX_IP_LEN 46

typedef struct {
    char name[MAX_NAME_LEN];
    char primary_dns[MAX_IP_LEN];
    char secondary_dns[MAX_IP_LEN];
} DnsEntry;

typedef struct {
    DnsEntry entries[MAX_DNS_ENTRIES];
    int count;
    int active_index; // -1 if DHCP or custom
    char selected_adapter[128]; // Empty means auto-detect active adapter
} AppConfig;

extern AppConfig g_config;

int config_load(void);
int config_save(void);

int config_add_entry(const char* name, const char* primary, const char* secondary);
int config_update_entry(int index, const char* name, const char* primary, const char* secondary);
int config_delete_entry(int index);

#endif // CONFIG_H
