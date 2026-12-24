/* Shared PS4 GPU firmware HOB contract. No firmware payload is stored here. */
#ifndef PS4_GPU_FW_H
#define PS4_GPU_FW_H
#include <stdint.h>
#define PS4_GPU_FW_COUNT 8u
#define PS4_GPU_FW_MAGIC UINT64_C(0x5746555047345350)
#define PS4_GPU_FW_VERSION 1u
#define PS4_GPU_FW_MAX_TOTAL (256u * 1024u)
struct ps4_gpu_fw_entry { uint32_t offset; uint32_t size; };
struct ps4_gpu_fw_store {
    uint64_t magic;
    uint32_t version;
    uint32_t total_bytes;
    struct ps4_gpu_fw_entry entries[PS4_GPU_FW_COUNT];
};
struct ps4_gpu_fw_hob {
    uint64_t store_phys;
    uint32_t total_bytes;
    uint32_t reserved;
};
#endif
