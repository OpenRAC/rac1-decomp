/*
 * The ring of the picture data for the IPU: slots with a DMA tag each, and the time stamps that belong to them.
 *
 * movie/vibuf.cpp in the original source; text 0x23CEC8-0x23DE98. Name and boundary from the NTSC split of this
 * game, mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/misc.h"
#include "structs/dma_regs.h"
#include "structs/movie.h"
#include "asm_functions/executable.h"
#include "core/kernel/semaphore.h"

/* Which slot an address is in. When the DMA has read the TAG_NEXT at the end, which has no data, its address is the one
   just behind that tag, among the tags and not in the ring. It goes on with the first slot. */
int getFIFOindex(ViBuf *buf, unsigned int address) {
    unsigned int mask = PHYSICAL_ADDRESS;
    if (address == (((buf->slot_count << 4) + (unsigned int)buf->tags + 16) & mask)) {
        return 0;
    }
    return (address - buf->data) >> VI_SLOT_LOG2;
}

/* Writes the control of the DMA from the IPU; all channels are held while it does. */
void setD3_CHCR(unsigned int control) {
    disable_interrupts();
    HW_REG(DMA_HOLD_WRITE) = HW_REG(DMA_HOLD_READ) | DMA_HOLD_ALL;
    HW_REG(DMA_FROM_IPU_CONTROL) = control;
    HW_REG(DMA_HOLD_WRITE) = HW_REG(DMA_HOLD_READ) & ~DMA_HOLD_ALL;
    enable_interrupts();
}

/* As setD3_CHCR, for the DMA to the IPU. */
void setD4_CHCR(unsigned int control) {
    disable_interrupts();
    HW_REG(DMA_HOLD_WRITE) = HW_REG(DMA_HOLD_READ) | DMA_HOLD_ALL;
    HW_REG(DMA_TO_IPU_CONTROL) = control;
    HW_REG(DMA_HOLD_WRITE) = HW_REG(DMA_HOLD_READ) & ~DMA_HOLD_ALL;
    enable_interrupts();
}

/* Writes a DMA tag. */
void scTag2(unsigned long *tag, unsigned int address, unsigned int id, unsigned int rows) {
    *tag = ((unsigned long)address << 32) | ((unsigned long)id << 28) | (unsigned long)rows;
}

/* The tags of the ring. */
#define TAG_REF_LAST 0 /* send these rows and stop */
#define TAG_NEXT 2
#define TAG_REF 3
#define SLOT_ROWS (VI_SLOT_SIZE / 16)

extern int viBufReset();

/* Makes an empty ring. */
int viBufCreate(ViBuf *buf, int data, unsigned int tags, int slot_count, TimeStamp *stamps, int stamp_count) {
    SemaParam sema;

    buf->data = data;
    buf->tags = (unsigned char *)UNCACHED(tags);
    buf->slot_count = slot_count;
    buf->size = slot_count << VI_SLOT_LOG2;
    buf->stamps = stamps;
    buf->stamp_count = stamp_count;
    sema.init_count = 1;
    sema.max_count = 1;
    buf->sema = create_semaphore(&sema);
    viBufReset(buf);
    buf->total_bytes = 0;
    return 1;
}

/* Empties the ring, and lets the DMA start at its first slot. */
int viBufReset(ViBuf *buf) {
    int i;

    buf->is_active = 1;
    buf->first_slot = 0;
    buf->used_slots = 0;
    buf->new_bytes = 0;
    buf->used_stamps = 0;
    buf->next_stamp = 0;

    for (i = 0; i < buf->stamp_count; i++) {
        buf->stamps[i].pts = -1;
        buf->stamps[i].dts = -1;
        buf->stamps[i].pos = 0;
        buf->stamps[i].len = 0;
    }

    for (i = 0; i < buf->slot_count; i++) {
        unsigned int mask = PHYSICAL_ADDRESS;
        scTag2((unsigned long *)(buf->tags + i * 16), ((i << VI_SLOT_LOG2) + buf->data) & mask, TAG_REF, SLOT_ROWS);
    }
    {
        unsigned int mask = PHYSICAL_ADDRESS;
        scTag2((unsigned long *)(buf->tags + i * 16), (unsigned int)buf->tags & mask, TAG_NEXT, 0);

        HW_REG(DMA_TO_IPU_COUNT) = 0;
        HW_REG(DMA_TO_IPU_ADDRESS) = buf->data & mask;
        HW_REG(DMA_TO_IPU_TAG) = (unsigned int)buf->tags & mask;
    }
    setD4_CHCR(DMA_CHAIN_FROM_MEMORY);
    return 1;
}

/* Gives the two places where new bytes can go: the second one is at the start of the ring, or has size 0. Two slots
   always stay free. */
void viBufBeginPut(ViBuf *buf, unsigned char **first, int *first_size, unsigned char **second, int *second_size) {
    int used;
    int put;
    int free;

    wait_semaphore(buf->sema);

    used = buf->used_slots + 2;
    put = ((buf->first_slot + buf->used_slots) << VI_SLOT_LOG2) + buf->new_bytes;
    free = ((buf->slot_count - used) << VI_SLOT_LOG2) - buf->new_bytes;
    put = put % buf->size;

    if (buf->size - put >= free) {
        *first = (unsigned char *)(buf->data + put);
        *first_size = free;
        *second = 0;
        *second_size = 0;
    } else {
        *first = (unsigned char *)(buf->data + put);
        *first_size = buf->size - put;
        *second = (unsigned char *)buf->data;
        *second_size = free - (buf->size - put);
    }

    signal_semaphore(buf->sema);
}

/* Says how many bytes were put there. */
void viBufEndPut(ViBuf *buf, int size) {
    wait_semaphore(buf->sema);
    buf->new_bytes += size;
    buf->total_bytes += size;
    signal_semaphore(buf->sema);
}

extern char dma_add_not_active_message[];

/* Gives the IPU the slots that became full: counts what the DMA has read, writes tags for the new slots (the last one
   stops), and starts the DMA again. The tag that was the last one must not stop any more. It is changed in memory, and
   also in the control register: that holds the id of the tag that the DMA has read already, and the DMA looks there
   when the data of the tag is done. Returns 0 while it is stopped. BUG: then the semaphore is not given back. */
int viBufAddDMA(ViBuf *buf) {
    int had_last = 0;
    unsigned int control;
    int slot;
    int read_slots;
    int new_slots;
    int i;
    int read_slot;
    int put_slot;

    wait_semaphore(buf->sema);
    if (buf->is_active == 0) {
        ErrMessage(dma_add_not_active_message);
        return 0;
    }
    setD4_CHCR(DMA_CHAIN_FROM_MEMORY);
    control = HW_REG(DMA_TO_IPU_CONTROL);
    read_slot = getFIFOindex(buf, HW_REG(DMA_TO_IPU_ADDRESS));
    read_slots = (read_slot + buf->slot_count - buf->first_slot) % buf->slot_count;
    buf->first_slot = (buf->first_slot + read_slots) % buf->slot_count;
    buf->used_slots -= read_slots;
    put_slot = (buf->first_slot + buf->used_slots) % buf->slot_count;

    new_slots = buf->new_bytes / VI_SLOT_SIZE;
    buf->new_bytes -= new_slots << VI_SLOT_LOG2;
    if (new_slots > 0) {
        int last = buf->slot_count - 1;
        int prev = (buf->first_slot + buf->used_slots + last) % buf->slot_count;
        scTag2((unsigned long *)(buf->tags + prev * 16), buf->data + (prev << VI_SLOT_LOG2), TAG_REF, SLOT_ROWS);
        had_last = 1;
    }
    slot = put_slot;
    for (i = 0; i < new_slots; i++) {
        int id = TAG_REF_LAST;
        if (i != new_slots - 1) {
            id = TAG_REF;
        }
        scTag2((unsigned long *)(buf->tags + slot * 16), buf->data + (slot << VI_SLOT_LOG2), id, SLOT_ROWS);
        slot = (slot + 1) % buf->slot_count;
    }
    buf->used_slots += new_slots;
    if (buf->used_slots != 0) {
        if (had_last) {
            control = (control & PHYSICAL_ADDRESS) | (TAG_REF << 28);
        }
        setD4_CHCR(control | DMA_BUSY);
    }
    signal_semaphore(buf->sema);
    return 1;
}

/* Stops the DMA to and from the IPU and keeps their registers. */
int viBufStopDMA(ViBuf *buf) {
    ViBuf *saved = buf;

    wait_semaphore(buf->sema);
    buf->is_active = 0;
    setD4_CHCR(DMA_CHAIN_FROM_MEMORY);
    saved->to_ipu_address = HW_REG(DMA_TO_IPU_ADDRESS);
    saved->to_ipu_tag = HW_REG(DMA_TO_IPU_TAG);
    saved->to_ipu_count = HW_REG(DMA_TO_IPU_COUNT);
    saved->to_ipu_control = HW_REG(DMA_TO_IPU_CONTROL);
    for (;;) {
        if (!(HW_REG(IPU_CONTROL) & IPU_OUTPUT_LEFT)) {
            break;
        }
    }
    setD3_CHCR(0);
    saved->from_ipu_address = HW_REG(DMA_FROM_IPU_ADDRESS);
    saved->from_ipu_count = HW_REG(DMA_FROM_IPU_COUNT);
    saved->from_ipu_control = HW_REG(DMA_FROM_IPU_CONTROL);
    saved->ipu_position = HW_REG(IPU_POSITION);
    saved->ipu_control = HW_REG(IPU_CONTROL);
    signal_semaphore(buf->sema);
    return 1;
}

/* Whether slot i of a ring is one of the `len` behind `start`. */
#define VB_IN_RANGE(i, start, len, count) \
    ((((i) + (count) - (start)) % (count)) >= 0 && (((i) + (count) - (start)) % (count)) < (len))

/* Goes on where viBufStopDMA stopped. What the IPU had read ahead is gone, so the DMA goes back by that; this may be
   in the slot before, or at the end of the ring. The DMA then sends the rest of that slot and goes on with the tag of
   the old slot. The id in the control register must fit the slot before: TAG_REF to go on, or TAG_REF_LAST to stop
   after it, when there is no full slot behind it. */
int viBufRestartDMA(ViBuf *buf) {
    ViBuf *saved = buf;
    int bit = IPU_BIT(saved->ipu_position);
    int ahead = IPU_READ_AHEAD(saved->ipu_position);
    unsigned int address = saved->to_ipu_address - (ahead << 4);
    unsigned int rows = saved->to_ipu_count + ahead;
    unsigned int control = saved->to_ipu_control | DMA_BUSY;
    unsigned int tag = saved->to_ipu_tag;

    wait_semaphore(buf->sema);

    if (address < buf->data) {
        int id;
        rows = (buf->data - address) >> 4;
        tag = (unsigned int)buf->tags & PHYSICAL_ADDRESS;
        address += buf->slot_count << VI_SLOT_LOG2;
        id = (saved->to_ipu_address != buf->data &&
              saved->to_ipu_address != buf->data + (buf->slot_count << VI_SLOT_LOG2))
                 ? TAG_REF
                 : TAG_REF_LAST;
        control = (saved->to_ipu_control & PHYSICAL_ADDRESS) | (id << 28) | DMA_BUSY;
        if (!VB_IN_RANGE(0, buf->first_slot, buf->used_slots, buf->slot_count)) {
            buf->first_slot = buf->slot_count - 1;
            buf->used_slots++;
        }
    } else {
        int old_slot = getFIFOindex(buf, saved->to_ipu_address);
        int slot = getFIFOindex(buf, address);
        if (old_slot != slot) {
            int id;
            int size = buf->slot_count << VI_SLOT_LOG2;
            rows = (buf->data + (old_slot << VI_SLOT_LOG2) - address) >> 4;
            tag = ((old_slot << 4) + (unsigned int)buf->tags) & PHYSICAL_ADDRESS;
            id = (buf->data + (saved->to_ipu_address - buf->data) % size ==
                  buf->data + (((buf->first_slot + buf->used_slots) % buf->slot_count) << VI_SLOT_LOG2))
                     ? TAG_REF_LAST
                     : TAG_REF;
            control = (saved->to_ipu_control & PHYSICAL_ADDRESS) | (id << 28) | DMA_BUSY;
            if (!VB_IN_RANGE(slot, buf->first_slot, buf->used_slots, buf->slot_count)) {
                buf->first_slot = slot;
                buf->used_slots++;
            }
        }
    }

    if (saved->from_ipu_address != 0 && saved->from_ipu_count != 0) {
        HW_REG(DMA_FROM_IPU_ADDRESS) = saved->from_ipu_address;
        HW_REG(DMA_FROM_IPU_COUNT) = saved->from_ipu_count;
        setD3_CHCR(saved->from_ipu_control | DMA_BUSY);
    }
    if (buf->used_slots != 0) {
        /* The highest bit is set while the IPU works. A command that is only a number of bits (BCLR) empties its input
           and makes it start at that bit. */
        for (;;) {
            if ((int)HW_REG(IPU_CONTROL) >= 0) {
                break;
            }
        }
        HW_REG(IPU_COMMAND) = bit;
        for (;;) {
            if ((int)HW_REG(IPU_CONTROL) >= 0) {
                break;
            }
        }
    }
    HW_REG(DMA_TO_IPU_ADDRESS) = address;
    HW_REG(DMA_TO_IPU_TAG) = tag;
    HW_REG(DMA_TO_IPU_COUNT) = rows;
    if (buf->used_slots != 0) {
        setD4_CHCR(control);
    }
    HW_REG(IPU_CONTROL) = saved->ipu_control;
    buf->is_active = 1;
    signal_semaphore(buf->sema);
    return 1;
}

/* Stops the DMA to the IPU. */
int viBufDelete(ViBuf *buf) {
    setD4_CHCR(DMA_CHAIN_FROM_MEMORY);
    HW_REG(DMA_TO_IPU_COUNT) = 0;
    HW_REG(DMA_TO_IPU_ADDRESS) = 0;
    HW_REG(DMA_TO_IPU_TAG) = 0;
    delete_semaphore(buf->sema);
    return 1;
}

/* How many bytes wait for the IPU. */
int viBufCount(ViBuf *buf) {
    int count;
    wait_semaphore(buf->sema);
    count = (buf->used_slots << VI_SLOT_LOG2) + buf->new_bytes;
    signal_semaphore(buf->sema);
    return count;
}

/* Makes the last slot count as full. */
void viBufFlush(ViBuf *buf) {
    wait_semaphore(buf->sema);
    buf->new_bytes = ((buf->new_bytes + VI_SLOT_SIZE - 1) / VI_SLOT_SIZE) * VI_SLOT_SIZE;
    signal_semaphore(buf->sema);
}

/* a % b. KEPT: a function, for how the division is checked. */
static inline int ring_mod(int a, int b) {
    return a % b;
}

/* Time stamps whose part of the ring is written over now are shortened or go away. */
int viBufModifyPts(ViBuf *buf, TimeStamp *new_stamp) {
    int i = (buf->next_stamp - buf->used_stamps + buf->stamp_count) % buf->stamp_count;
    int size = buf->slot_count << VI_SLOT_LOG2;
    int goes_on = 1;
    TimeStamp *stamp;

    if (buf->used_stamps > 0) {
        while (goes_on && (stamp = &buf->stamps[i])->len != 0 && new_stamp->len != 0) {
            if (ring_mod(stamp->pos + size - new_stamp->pos, size) < new_stamp->len) {
                int overlap = new_stamp->pos + new_stamp->len - stamp->pos;
                if (stamp->len < overlap) {
                    overlap = stamp->len;
                }
                stamp->pos = (stamp->pos + overlap) % size;
                stamp->len -= overlap;
                if (stamp->len == 0) {
                    if (stamp->pts >= 0) {
                        stamp->pts = -1;
                        stamp->dts = -1;
                        stamp->pos = 0;
                        stamp->len = 0;
                    }
                    buf->used_stamps = (buf->used_stamps - 1 < 0) ? 0 : buf->used_stamps - 1;
                }
            } else {
                goes_on = 0;
            }
            i = (i + 1) % buf->stamp_count;
        }
    }
    return 0;
}

/* Adds a time stamp. Returns 0 when there is no room. */
int viBufPutTs(ViBuf *buf, TimeStamp *stamp) {
    int ok = 0;
    wait_semaphore(buf->sema);
    if (buf->used_stamps < buf->stamp_count) {
        viBufModifyPts(buf, stamp);
        if (stamp->pts >= 0 || stamp->dts >= 0) {
            buf->stamps[buf->next_stamp].pts = stamp->pts;
            buf->stamps[buf->next_stamp].dts = stamp->dts;
            buf->stamps[buf->next_stamp].pos = stamp->pos;
            buf->stamps[buf->next_stamp].len = stamp->len;
            buf->used_stamps++;
            buf->next_stamp = (buf->next_stamp + 1) % buf->stamp_count;
        }
        ok = 1;
    }
    signal_semaphore(buf->sema);
    return ok;
}

/* As viBufPutTs, with a name of its own for viBufGetTs. */
static inline int ts_dist(int a, int size) {
    return a % size;
}

/* Finds the time stamp of what the IPU reads now, looking from the oldest on. pts and dts are -1 when there is none.
   The times of the one that is found are cleared, so that they are given only once.
   BUG: it then takes the oldest one off the list, which need not be the one that was found. An older one goes away
   without having been used, and the found one stays, with its times cleared.
   BUG: the bit comes from the last viBufStopDMA (ViBuf.ipu_position) and not from now; that is less than 16 bytes. */
int viBufGetTs(ViBuf *buf, TimeStamp *stamp) {
    unsigned int address = HW_REG(DMA_TO_IPU_ADDRESS);
    unsigned int position = HW_REG(IPU_POSITION);
    int bit = IPU_BIT(buf->ipu_position);
    int size = buf->slot_count << VI_SLOT_LOG2;
    int found = 0;
    int pos;
    int used;
    int next;
    int i;

    address -= IPU_READ_AHEAD(position) << 4;
    wait_semaphore(buf->sema);
    stamp->pts = -1;
    stamp->dts = -1;
    address += bit >> 3;
    address += size;
    pos = (address - buf->data) % size;
    used = buf->used_stamps;
    next = buf->next_stamp;
    for (i = 0; i < used && !found; i++) {
        int number = (next - used + buf->stamp_count + i) % buf->stamp_count;
        if (ts_dist(pos + size - buf->stamps[number].pos, size) < buf->stamps[number].len) {
            found = 1;
            stamp->pts = buf->stamps[number].pts;
            stamp->dts = buf->stamps[number].dts;
            buf->stamps[number].pts = -1;
            buf->stamps[number].dts = -1;
            buf->used_stamps -= (buf->used_stamps < 2) ? buf->used_stamps : 1;
        }
    }
    signal_semaphore(buf->sema);
    return 1;
}
