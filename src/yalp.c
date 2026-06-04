/*
 * yalp.c
 *
 */

/* strnlen requires _POSIX_C_SOURCE >= 200809L on some libc implementations */
#define _POSIX_C_SOURCE 200809L

/*
 * Writes MoTeC .ld data-log files (little-endian binary format).
 *
 */

#include "yalp/yalp.h"
#include "full_header.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>

/* ── Portability helpers ─────────────────────────────────────────────────── */

/*
 * All values in the .ld format are little-endian.
 * These helpers write scalars without assuming host byte order.
 */

static int write_u8(FILE *fp, uint8_t v)
{
    return fwrite(&v, 1, 1, fp) == 1 ? 0 : -1;
}

static int write_u16le(FILE *fp, uint16_t v)
{
    uint8_t b[2] = { (uint8_t)(v), (uint8_t)(v >> 8) };
    return fwrite(b, 1, 2, fp) == 2 ? 0 : -1;
}

static int write_i16le(FILE *fp, int16_t v)
{
    return write_u16le(fp, (uint16_t)v);
}

static int write_u32le(FILE *fp, uint32_t v)
{
    uint8_t b[4] = {
        (uint8_t)(v),
        (uint8_t)(v >> 8),
        (uint8_t)(v >> 16),
        (uint8_t)(v >> 24)
    };
    return fwrite(b, 1, 4, fp) == 4 ? 0 : -1;
}

static int write_i32le(FILE *fp, int32_t v)
{
    return write_u32le(fp, (uint32_t)v);
}

static int write_f32le(FILE *fp, float v)
{
    uint32_t bits;
    memcpy(&bits, &v, 4);
    return write_u32le(fp, bits);
}

static int write_zeros(FILE *fp, size_t n)
{
    uint8_t zero = 0;
    for (size_t i = 0; i < n; i++) {
        if (fwrite(&zero, 1, 1, fp) != 1) return -1;
    }
    return 0;
}

/*
 * Write a fixed-width, zero-padded string field.
 * Copies up to max_len bytes from src; pads the remainder with 0x00.
 */
static int write_string(FILE *fp, size_t max_len, const char *src)
{
    size_t src_len = src ? strnlen(src, max_len) : 0;
    if (src_len > 0 && fwrite(src, 1, src_len, fp) != src_len) return -1;
    return write_zeros(fp, max_len - src_len);
}

/* ── Full-header template ────────────────────────────────────────────────── */
/*
 * The Rust source references a FULL_HEADER constant that pre-fills the entire
 * header region (0x0000–0x3447) before the writer overlays the known fields.
 * We replicate that behaviour by writing 0x3448 zero bytes first, then seeking
 * back to position 0 to stamp the known fields on top.
 *
 * If you have the original FULL_HEADER blob you can replace the write_zeros
 * call with a fwrite of that blob.
 */
///#define FULL_HEADER_SIZE 0x3448u   /* 13384 bytes */

/* ── Header writer ───────────────────────────────────────────────────────── */

static int write_header(FILE *fp, const yLDHeader *hdr)
{
    /* 1. Zero-fill the entire header region */
    if (fseek(fp, 0, SEEK_SET) != 0) return -1;
    //if (write_zeros(fp, FULL_HEADER_SIZE) != 0) return -1;

    fwrite(FULL_HEADER,1,FULL_HEADER_SIZE,fp);
    /* 2. Seek back to 0 and overlay the known fields */
    if (fseek(fp, 0, SEEK_SET) != 0) return -1;

    /* 0x0000  marker */
    if (write_u32le(fp, YALP_LD_HEADER_MARKER) != 0) return -1;

    /* 0x0004  unknown = 0 */
    if (write_u32le(fp, 0x00000000) != 0) return -1;

    /* 0x0008  channel_meta_ptr */
    if (write_u32le(fp, hdr->channel_meta_ptr) != 0) return -1;

    /* 0x000C  channel_data_ptr */
    if (write_u32le(fp, hdr->channel_data_ptr) != 0) return -1;

    /* 0x0010  unknown × 20 bytes */
    if (write_zeros(fp, 20) != 0) return -1;

    /* 0x0024  event_ptr */
    if (write_u32le(fp, hdr->event_ptr) != 0) return -1;

    /* 0x0028  unknown × 24 bytes */
    if (write_zeros(fp, 24) != 0) return -1;

    /* 0x0040  three unknown u16s */
    if (write_u16le(fp, 0x0000) != 0) return -1;
    if (write_u16le(fp, 0x4240) != 0) return -1;
    if (write_u16le(fp, 0x000F) != 0) return -1;

    /* 0x0046  device_serial */
    if (write_u32le(fp, hdr->device_serial) != 0) return -1;

    /* 0x004A  device_type (8 bytes) */
    if (write_string(fp, 8, hdr->device_type) != 0) return -1;

    /* 0x0052  device_version */
    if (write_u16le(fp, hdr->device_version) != 0) return -1;

    /* 0x0054  unknown = 0x0080 */
    if (write_u16le(fp, 0x0080) != 0) return -1;

    /* 0x0056  num_channels */
    if (write_u32le(fp, hdr->num_channels) != 0) return -1;

    /* 0x005A  unknown = 0x00010064 */
    if (write_u32le(fp, 0x00010064) != 0) return -1;

    /* 0x005E  date_string (16 bytes) */
    if (write_string(fp, 16, hdr->date_string) != 0) return -1;

    /* 0x006E  unknown string (16 bytes) */
    if (write_string(fp, 16, "") != 0) return -1;

    /* 0x007E  time_string (16 bytes) */
    if (write_string(fp, 16, hdr->time_string) != 0) return -1;

    /* 0x008E  unknown string (16 bytes) */
    if (write_string(fp, 16, "") != 0) return -1;

    /* 0x009E  driver (64 bytes) */
    if (write_string(fp, 64, hdr->driver) != 0) return -1;

    /* 0x00DE  vehicleid (64 bytes) */
    if (write_string(fp, 64, hdr->vehicleid) != 0) return -1;

    /* 0x011E  unknown (64 bytes) */
    if (write_string(fp, 64, "") != 0) return -1;

    /* 0x015E  venue (64 bytes) */
    if (write_string(fp, 64, hdr->venue) != 0) return -1;

    /* 0x019E  unknown (64 bytes) */
    if (write_string(fp, 64, "") != 0) return -1;

    /* 0x01DE  unknown × 1024 bytes */
    if (write_zeros(fp, 1024) != 0) return -1;

    /* 0x05DE  ProLogging marker */
    if (write_u32le(fp, 0x00D20822) != 0) return -1;
    if (write_u16le(fp, 0x0000) != 0) return -1;

    /* 0x05E4  session (64 bytes) */
    if (write_string(fp, 64, hdr->session) != 0) return -1;

    /* 0x0624  short_comment (64 bytes) */
    if (write_string(fp, 64, hdr->short_comment) != 0) return -1;

    /* 0x0664  tail padding */
    if (write_zeros(fp, 8) != 0) return -1;
    if (write_u8(fp, 99) != 0) return -1;
    if (write_zeros(fp, 117) != 0) return -1;

    /* Event block is not implemented (TODO in the Rust source as well) */

    return 0;
}

/* ── Channel helpers ─────────────────────────────────────────────────────── */

/*
 * Returns the total byte-size of all samples for a channel.
 * sample_count × bytes_per_sample
 */
static uint32_t channel_data_size(const yLDChannelMetadata *meta, uint32_t sample_count)
{
    return sample_count * (uint32_t)yalp_ld_datatype_size(meta->datatype);
}

/* ── Channel metadata writer ─────────────────────────────────────────────── */

static int write_channel_metadata(FILE *fp, uint32_t addr, const yLDChannelMetadata *ch)
{
    if (fseek(fp, (long)addr, SEEK_SET) != 0) return -1;

    if (write_u32le(fp, ch->prev_addr)  != 0) return -1;
    if (write_u32le(fp, ch->next_addr)  != 0) return -1;
    if (write_u32le(fp, ch->data_addr)  != 0) return -1;
    if (write_u32le(fp, ch->data_count) != 0) return -1;

    /* unknown = 4 */
    if (write_u16le(fp, 4u) != 0) return -1;

    if (write_u16le(fp, yalp_ld_datatype_type(ch->datatype)) != 0) return -1;
    if (write_u16le(fp, yalp_ld_datatype_size(ch->datatype)) != 0) return -1;

    if (write_u16le(fp, ch->sample_rate) != 0) return -1;
    if (write_u16le(fp, ch->offset)      != 0) return -1;
    if (write_u16le(fp, ch->mul)         != 0) return -1;
    if (write_u16le(fp, ch->scale)       != 0) return -1;
    if (write_i16le(fp, ch->dec_places)  != 0) return -1;

    if (write_string(fp, 32, ch->name)       != 0) return -1;
    if (write_string(fp,  8, ch->short_name) != 0) return -1;
    if (write_string(fp, 12, ch->unit)       != 0) return -1;

    /* unknown = 201, then 39 zero bytes */
    if (write_u8(fp, 201)   != 0) return -1;
    if (write_zeros(fp, 39) != 0) return -1;

    return 0;
}

/* ── Sample writer ───────────────────────────────────────────────────────── */

static int write_samples(FILE *fp, uint32_t addr, const yLDSample *samples, uint32_t count)
{
    if (fseek(fp, (long)addr, SEEK_SET) != 0) return -1;

    for (uint32_t i = 0; i < count; i++) {
        int rc;
        switch (samples[i].type) {
            case YALP_DATATYPE_I16: rc = write_i16le(fp, samples[i].value.i16); break;
            case YALP_DATATYPE_I32: rc = write_i32le(fp, samples[i].value.i32); break;
            case YALP_DATATYPE_F32: rc = write_f32le(fp, samples[i].value.f32); break;
            default:           rc = -1; break;
        }
        if (rc != 0) return -1;
    }
    return 0;
}

/* ── Public API ──────────────────────────────────────────────────────────── */

int yalp_ld_write(FILE *fp, const yLDHeader *header, yLDChannel *channels, uint32_t num_channels)
{

    /* ── 1. Compute addresses ── */

    /*
     * Layout (all offsets from file start):
     *   [0x0000 … 0x3447]  header region   (FULL_HEADER_SIZE bytes)
     *   [0x3448 … ]        channel metadata (num_channels × LD_CHANNEL_ENTRY_SIZE bytes)
     *   [ … ]              sample data      (each channel's samples, back-to-back)
     */

    uint32_t meta_addresses[num_channels];
    uint32_t sample_addresses[num_channels];

    /* Compute per-channel data sizes (we need sample_count from the channel) */
    uint32_t data_sizes[num_channels];
    for (uint32_t i = 0; i < num_channels; i++) {
        data_sizes[i] = channel_data_size(&channels[i].meta,
                                          channels[i].sample_count);
    }

    for (uint32_t i = 0; i < num_channels; i++) {
        meta_addresses[i] = (uint32_t)(YALP_LD_CHANNEL_META_START
                                   + i * YALP_LD_CHANNEL_ENTRY_SIZE);
    }

    uint32_t sample_base = (uint32_t)(YALP_LD_CHANNEL_META_START
                                      + num_channels * YALP_LD_CHANNEL_ENTRY_SIZE);
    uint32_t running = 0;
    for (uint32_t i = 0; i < num_channels; i++) {
        sample_addresses[i] = sample_base + running;
        running += data_sizes[i];
    }

    /* ── 2. Write header ── */
    if (write_header(fp, header) != 0) return -1;

    /* ── 3. Write channel metadata ── */
    for (uint32_t i = 0; i < num_channels; i++) {
        yLDChannelMetadata meta = channels[i].meta;

        meta.prev_addr  = (i == 0) ? 0 : meta_addresses[i - 1];
        meta.next_addr  = (i + 1 < num_channels) ? meta_addresses[i + 1] : 0;
        meta.data_count = channels[i].sample_count;
        meta.data_addr  = sample_addresses[i];

        if (write_channel_metadata(fp, meta_addresses[i], &meta) != 0) return -1;
    }

    /* ── 4. Write sample data ── */
    for (uint32_t i = 0; i < num_channels; i++) {
        if (write_samples(fp, sample_addresses[i],
                          channels[i].samples,
                          channels[i].sample_count) != 0) return -1;
    }

    return 0;
}
