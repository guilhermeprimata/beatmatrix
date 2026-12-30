/* BEATMATRIX - Atomic A/B NOR Flash persistence with CRC32 + Foreign Magic Guard + SysEx */
#ifndef BMX_STORAGE_H
#define BMX_STORAGE_H

#include "bmx/types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    BMX_STORE_OK = 0,
    BMX_STORE_ERR_IO,
    BMX_STORE_ERR_FOREIGN
} bmx_storage_result_t;

typedef struct {
    bool   (*read)(uint32_t slot, uint32_t offset, void *dst, size_t len);
    bool   (*erase_slot)(uint32_t slot);
    bool   (*write)(uint32_t slot, uint32_t offset, const void *src, size_t len);
    uint32_t slot_count;
} bmx_storage_io_t;

uint32_t             bmx_crc32(const void *data, size_t len);
bool                 bmx_storage_load(const bmx_storage_io_t *io, bmx_save_t *out_save, uint32_t *out_seq_gen);
bmx_storage_result_t bmx_storage_save(const bmx_storage_io_t *io, const bmx_save_t *save, bool force_overwrite_foreign);

#endif
