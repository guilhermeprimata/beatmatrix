#ifndef BMX_SPSC_H
#define BMX_SPSC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(BMX_TARGET_FM1)
/* JieLi pi32v2 Clang lacks <stdatomic.h> __sync_val_compare_and_swap_4.
 * Single-core ARM/pi32v2 main-loop <-> audio-ISR SPSC uses volatile + compiler barrier. */
typedef volatile uint32_t bmx_atomic_u32_t;
#define BMX_ATOM_INIT(v)     (v)
#define BMX_ATOM_LOAD(a)     (*(a))
#define BMX_ATOM_STORE(a, v) do { __asm__ volatile("" ::: "memory"); *(a) = (v); __asm__ volatile("" ::: "memory"); } while (0)
#else
#include <stdatomic.h>
typedef _Atomic uint32_t bmx_atomic_u32_t;
#define BMX_ATOM_INIT(v)     (v)
#define BMX_ATOM_LOAD(a)     atomic_load_explicit((a), memory_order_acquire)
#define BMX_ATOM_STORE(a, v) atomic_store_explicit((a), (v), memory_order_release)
#endif

#define BMX_SPSC_CAP 64u /* power of 2 */

typedef struct {
    uint8_t  type;
    uint8_t  a;
    uint8_t  b;
    uint8_t  c;
    int32_t  i32;
    float    f32;
} bmx_msg_t;

typedef struct {
    bmx_msg_t        buf[BMX_SPSC_CAP];
    bmx_atomic_u32_t head;
    bmx_atomic_u32_t tail;
} bmx_spsc_t;

static inline void bmx_spsc_init(bmx_spsc_t *q)
{
    BMX_ATOM_STORE(&q->head, 0u);
    BMX_ATOM_STORE(&q->tail, 0u);
}

static inline bool bmx_spsc_push(bmx_spsc_t *q, const bmx_msg_t *msg)
{
    uint32_t h = BMX_ATOM_LOAD(&q->head);
    uint32_t next = (h + 1u) & (BMX_SPSC_CAP - 1u);
    if (next == BMX_ATOM_LOAD(&q->tail)) {
        return false;
    }
    q->buf[h] = *msg;
    BMX_ATOM_STORE(&q->head, next);
    return true;
}

static inline bool bmx_spsc_pop(bmx_spsc_t *q, bmx_msg_t *out)
{
    uint32_t t = BMX_ATOM_LOAD(&q->tail);
    if (t == BMX_ATOM_LOAD(&q->head)) {
        return false;
    }
    *out = q->buf[t];
    BMX_ATOM_STORE(&q->tail, (t + 1u) & (BMX_SPSC_CAP - 1u));
    return true;
}

#endif /* BMX_SPSC_H */
