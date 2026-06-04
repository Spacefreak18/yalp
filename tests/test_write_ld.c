/*
 * tests/test_write_ld.c
 *
 * Basic tests for the motec_ld writer.
 * Usage: test_write_ld <single|multi|f32>
 */

#include "yalp/yalp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ── helpers ─────────────────────────────────────────────────────────────── */

static yLDHeader make_header(uint32_t num_channels)
{
    yLDHeader h;
    memset(&h, 0, sizeof(h));
    h.channel_meta_ptr = 13384;
    h.channel_data_ptr = 23056;
    h.event_ptr        = 1762;
    h.device_serial    = 12007;
    h.device_version   = 420;
    h.num_channels     = num_channels;
    strncpy(h.device_type,   "ADL",           sizeof(h.device_type)   - 1);
    strncpy(h.date_string,   "23/11/2005",    sizeof(h.date_string)   - 1);
    strncpy(h.time_string,   "09:53:00",      sizeof(h.time_string)   - 1);
    strncpy(h.vehicleid,     "11A",           sizeof(h.vehicleid)     - 1);
    strncpy(h.venue,         "Calder",        sizeof(h.venue)         - 1);
    strncpy(h.session,       "2",             sizeof(h.session)       - 1);
    strncpy(h.short_comment, "test",          sizeof(h.short_comment) - 1);
    return h;
}

static int check(int cond, const char *msg)
{
    if (!cond) { fprintf(stderr, "FAIL: %s\n", msg); return 1; }
    printf("PASS: %s\n", msg);
    return 0;
}

/* ── test: single I16 channel ─────────────────────────────────────────────── */

static int test_single(void)
{
    int failures = 0;
    const char *path = "test_single.ld";

    yLDHeader hdr = make_header(1);

    yLDChannelMetadata meta;
    memset(&meta, 0, sizeof(meta));
    meta.datatype    = YALP_DATATYPE_I16;
    meta.sample_rate = 2;
    meta.mul         = 1;
    meta.scale       = 1;
    meta.dec_places  = 1;
    strncpy(meta.name,       "Air Temp Inlet", sizeof(meta.name)       - 1);
    strncpy(meta.short_name, "Air Tem",        sizeof(meta.short_name) - 1);
    strncpy(meta.unit,       "C",              sizeof(meta.unit)       - 1);

    yLDSample samples[] = 
    {
        yalp_ld_sample_i16(0), yalp_ld_sample_i16(1),
        yalp_ld_sample_i16(2), yalp_ld_sample_i16(3),
    };
    uint32_t count = 4;

    yLDChannel channels[1] = {{ meta, samples, count }};

    FILE *fp = fopen(path, "wb");
    failures += check(fp != NULL, "open file for writing");
    if (!fp) return failures;

    int rc = yalp_ld_write(fp, &hdr, channels, 1);
    fclose(fp);
    failures += check(rc == 0, "ld_write returns 0");

    /* Read back and verify sample bytes at known offset */
    fp = fopen(path, "rb");
    failures += check(fp != NULL, "reopen file for reading");
    if (!fp) return failures;

    /* Channel meta starts at 13384; data starts at 13384 + 1*112 = 13496 */
    fseek(fp, 13384 + 112, SEEK_SET);
    uint8_t buf[8];
    fread(buf, 1, 8, fp);
    fclose(fp);
    remove(path);

    /* Expect LE i16: 0,1,2,3 */
    const uint8_t expected[] = {0x00,0x00, 0x01,0x00, 0x02,0x00, 0x03,0x00};
    failures += check(memcmp(buf, expected, 8) == 0, "I16 sample bytes correct");

    return failures;
}

/* ── test: two channels (I16 + I32) ──────────────────────────────────────── */

static int test_multi(void)
{
    int failures = 0;
    const char *path = "test_multi.ld";

    yLDHeader hdr = make_header(2);

    yLDChannelMetadata meta0;
    memset(&meta0, 0, sizeof(meta0));
    meta0.datatype    = YALP_DATATYPE_I16;
    meta0.sample_rate = 2;
    meta0.mul = meta0.scale = 1;
    meta0.dec_places = 1;
    strncpy(meta0.name, "Throttle", sizeof(meta0.name) - 1);
    strncpy(meta0.short_name, "TPS",  sizeof(meta0.short_name) - 1);
    strncpy(meta0.unit, "%",          sizeof(meta0.unit) - 1);

    yLDSample s0[] = {
        yalp_ld_sample_i16(0), yalp_ld_sample_i16(500),
        yalp_ld_sample_i16(750), yalp_ld_sample_i16(1000),
    };

    yLDChannelMetadata meta1;
    memset(&meta1, 0, sizeof(meta1));
    meta1.datatype    = YALP_DATATYPE_I32;
    meta1.sample_rate = 2;
    meta1.mul = meta1.scale = 1;
    meta1.dec_places = 7;
    strncpy(meta1.name, "GPS Latitude", sizeof(meta1.name) - 1);
    strncpy(meta1.short_name, "GPS Lat",  sizeof(meta1.short_name) - 1);
    strncpy(meta1.unit, "deg",            sizeof(meta1.unit) - 1);

    yLDSample s1[] = 
    {
        yalp_ld_sample_i32(387867788), yalp_ld_sample_i32(387867788),
        yalp_ld_sample_i32(387867777), yalp_ld_sample_i32(387867788),
    };

    yLDChannel channels[2] = 
    {
        { meta0, s0, 4 },
        { meta1, s1, 4 },
    };

    FILE *fp = fopen(path, "wb");
    failures += check(fp != NULL, "open file for writing");
    if (!fp) return failures;

    int rc = yalp_ld_write(fp, &hdr, channels, 2);
    fclose(fp);
    failures += check(rc == 0, "ld_write returns 0");

    /* Verify ch0 next_addr points to ch1 meta (13384 + 112 = 13496 = 0x34B8) */
    fp = fopen(path, "rb");
    failures += check(fp != NULL, "reopen for reading");
    if (!fp) return failures;

    fseek(fp, 13384 + 4, SEEK_SET); /* next_addr field of ch0 */
    uint8_t na[4];
    fread(na, 1, 4, fp);
    fclose(fp);
    remove(path);

    uint32_t next_addr = (uint32_t)na[0] | ((uint32_t)na[1]<<8)
                       | ((uint32_t)na[2]<<16) | ((uint32_t)na[3]<<24);
    failures += check(next_addr == 13384 + 112, "ch0 next_addr points to ch1 meta");

    return failures;
}

/* ── test: F32 channel ────────────────────────────────────────────────────── */

static int test_f32(void)
{
    int failures = 0;
    const char *path = "test_f32.ld";

    yLDHeader hdr = make_header(1);

    yLDChannelMetadata meta;
    memset(&meta, 0, sizeof(meta));
    meta.datatype    = YALP_DATATYPE_F32;
    meta.sample_rate = 10;
    meta.mul = meta.scale = 1;
    meta.dec_places = 2;
    strncpy(meta.name,       "Engine Speed", sizeof(meta.name)       - 1);
    strncpy(meta.short_name, "RPM",          sizeof(meta.short_name) - 1);
    strncpy(meta.unit,       "rpm",          sizeof(meta.unit)       - 1);

    /* Simulate converting doubles to F32 samples */
    double raw_rpms[] = { 800.0, 1200.5, 3500.25, 6000.0 };
    yLDSample samples[4];
    for (int i = 0; i < 4; i++)
        samples[i] = yalp_ld_sample_f32((float)raw_rpms[i]);

    yLDChannel channels[1] = {{ meta, samples, 4 }};

    FILE *fp = fopen(path, "wb");
    failures += check(fp != NULL, "open file for writing");
    if (!fp) return failures;

    int rc = yalp_ld_write(fp, &hdr, channels, 1);
    fclose(fp);
    failures += check(rc == 0, "ld_write returns 0");

    /* Read back first F32 sample and check it round-trips */
    fp = fopen(path, "rb");
    failures += check(fp != NULL, "reopen for reading");
    if (!fp) return failures;

    fseek(fp, 13384 + 112, SEEK_SET); /* data after 1 channel meta */
    uint8_t fbuf[4];
    fread(fbuf, 1, 4, fp);
    fclose(fp);
    remove(path);

    float result;
    memcpy(&result, fbuf, 4);
    failures += check(result == 800.0f, "F32 first sample round-trips correctly");

    return failures;
}

/* ── main ─────────────────────────────────────────────────────────────────── */

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        fprintf(stderr, "Usage: %s <single|multi|f32>\n", argv[0]);
        return 1;
    }

    int failures = 0;
    if      (strcmp(argv[1], "single") == 0) failures = test_single();
    else if (strcmp(argv[1], "multi")  == 0) failures = test_multi();
    else if (strcmp(argv[1], "f32")    == 0) failures = test_f32();
    else
    {
        fprintf(stderr, "Unknown test: %s\n", argv[1]);
        return 1;
    }

    if (failures)
    {
        fprintf(stderr, "%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("All tests passed.\n");
    return 0;
}
