#ifndef YALP_H
#define YALP_H

#include <stdint.h>
#include <stdio.h>

/* ── Constants ─────────────────────────────────────────────────────────────── */

#define YALP_LD_HEADER_MARKER   0x40
#define YALP_LD_CHANNEL_META_START 0x3448   /* 13384 decimal */
#define YALP_LD_CHANNEL_ENTRY_SIZE 112      /* bytes per ChannelMetadata record    */

/* ── Datatypes ──────────────────────────────────────────────────────────────── */

typedef enum
{
    YALP_DATATYPE_I16 = 0,
    YALP_DATATYPE_I32 = 1,
    YALP_DATATYPE_F32 = 2,
} yLDDatatype;

static inline uint16_t yalp_ld_datatype_type(yLDDatatype dt)
{
    switch (dt)
    {
        case YALP_DATATYPE_I16:
            return 3;
        case YALP_DATATYPE_I32:
            return 5;  // integer family

        case YALP_DATATYPE_F32:
            return 7;  // float family

        default:
            return 999;  // invalid
    }
}

/* Returns the byte-size of one sample for this datatype */
static inline uint16_t yalp_ld_datatype_size(yLDDatatype dt)
{
    switch (dt) {
        case YALP_DATATYPE_I16: return 2;
        case YALP_DATATYPE_I32: return 4;
        case YALP_DATATYPE_F32: return 4;
        default:           return 2;
    }
}

/* ── Sample ─────────────────────────────────────────────────────────────────── */

typedef struct
{
    yLDDatatype type;
    union {
        int16_t i16;
        int32_t i32;
        float   f32;
    } value;
} yLDSample;

static inline yLDSample yalp_ld_sample_i16(int16_t v) { yLDSample s; s.type = YALP_DATATYPE_I16; s.value.i16 = v; return s; }
static inline yLDSample yalp_ld_sample_i32(int32_t v) { yLDSample s; s.type = YALP_DATATYPE_I32; s.value.i32 = v; return s; }
static inline yLDSample yalp_ld_sample_f32(float   v) { yLDSample s; s.type = YALP_DATATYPE_F32; s.value.f32 = v; return s; }

/* ── Header ─────────────────────────────────────────────────────────────────── */

typedef struct
{
    uint32_t channel_meta_ptr;   /* pointer to first channel metadata block  */
    uint32_t channel_data_ptr;   /* pointer to first channel data block       */
    uint32_t event_ptr;          /* pointer to event block                    */
    uint32_t device_serial;
    char     device_type[9];     /* max 8 chars + NUL                         */
    uint16_t device_version;
    uint32_t num_channels;
    char     date_string[17];    /* max 16 chars + NUL                        */
    char     time_string[17];
    char     driver[65];         /* max 64 chars + NUL                        */
    char     vehicleid[65];
    char     venue[65];
    char     session[65];
    char     short_comment[65];
} yLDHeader;

/* ── ChannelMetadata ─────────────────────────────────────────────────────────── */

typedef struct
{
    /* These are filled in automatically by ld_write() */
    uint32_t prev_addr;
    uint32_t next_addr;
    uint32_t data_addr;
    uint32_t data_count;

    yLDDatatype datatype;
    uint16_t   sample_rate;
    uint16_t   offset;
    uint16_t   mul;
    uint16_t   scale;
    int16_t    dec_places;

    char name[33];        /* max 32 + NUL */
    char short_name[9];   /* max  8 + NUL */
    char unit[13];        /* max 12 + NUL */
} yLDChannelMetadata;

/* ── Channel (metadata + samples together) ─────────────────────────────────── */

typedef struct
{
    yLDChannelMetadata meta;
    yLDSample         *samples;
    uint32_t          sample_count;
} yLDChannel;

/* ── Writer API ─────────────────────────────────────────────────────────────── */

/**
 * Write a complete MoTeC .ld file.
 *
 * @param fp           Open file handle (must be writable & seekable, opened with "wb").
 * @param header       Pointer to a populated LDHeader.
 * @param channels     Array of LDChannel structures.
 * @param num_channels Number of entries in @channels.
 * @return  0 on success, non-zero on I/O error.
 */
int yalp_ld_write(FILE *fp, const yLDHeader *header, yLDChannel *channels, uint32_t num_channels);

#endif /* YALP_H */
