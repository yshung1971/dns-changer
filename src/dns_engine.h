#ifndef DNS_ENGINE_H
#define DNS_ENGINE_H

#define MAX_ADAPTERS 16
#define MAX_ADAPTER_NAME 128

typedef struct {
    char name[MAX_ADAPTER_NAME]; // Interface Name e.g. "Wi-Fi", "Ethernet"
    char desc[256];              // Description
    int is_up;
} NetAdapterInfo;

typedef struct {
    NetAdapterInfo adapters[MAX_ADAPTERS];
    int count;
} AdapterList;

int dns_get_adapters(AdapterList* list);
int dns_apply(const char* adapter_name, const char* primary_dns, const char* secondary_dns);
int dns_set_dhcp(const char* adapter_name);
int dns_flush_cache(void);

#endif // DNS_ENGINE_H
