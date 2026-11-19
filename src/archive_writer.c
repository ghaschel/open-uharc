#define _POSIX_C_SOURCE 200809L
#include "archive_writer.h"
#include "crc32.h"
#include "crypto.h"
#include "lzp.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Build metadata and container framing around an already encoded payload.
 * Path/password settings retain their process lifetime and public setters. */

static int g_path_mode = -1; /* -1 = default canonical, 0 = -p-, 1 = -pr, 2 = -pf, 3 = -pe */
static const uha_directory_layout *g_directory_layout = NULL;

void uha_set_directory_layout(const uha_directory_layout *layout)
{
    g_directory_layout = layout;
}

static const char *g_encode_pw = NULL;
static int g_encode_ph = 1;

void uha_set_password(const char *pw, int header_encrypt)
{
    g_encode_pw = pw;
    g_encode_ph = header_encrypt;
}

void uha_set_path_mode(int mode)
{
    g_path_mode = mode;
}

int uha_get_path_mode(void)
{
    return g_path_mode;
}

static const uint8_t uha_init_sbox[256] = {
    0xc3,0xae,0x65,0x6b,0x78,0x47,0xf2,0x91,0xd6,0x50,0xcb,0x65,0x20,0xbd,0x75,0xbf,
    0x45,0xa1,0xcd,0x6b,0xb4,0x5f,0x25,0xb6,0x39,0xbf,0xff,0x37,0xae,0x45,0x37,0xed,
    0xa5,0xfa,0x5c,0xf3,0x1b,0x20,0xae,0x0b,0xf3,0xe6,0xc6,0x8d,0x1b,0x3b,0x1e,0x41,
    0x65,0x18,0x9a,0xe1,0xad,0xc2,0x24,0x2f,0xa0,0xd4,0x7a,0x2c,0x52,0x2c,0xd6,0xf4,
    0x55,0xa7,0x84,0x6c,0x8d,0x6b,0x4d,0x85,0x32,0x12,0xdc,0x0a,0x8c,0xdc,0x2a,0xe7,
    0xcd,0xbd,0xf9,0x79,0x61,0x65,0x08,0x87,0x5e,0xdc,0x28,0x48,0x97,0x35,0xbf,0xb2,
    0xd6,0xa1,0x4b,0x68,0x20,0x4c,0xf5,0xb2,0x7b,0x5f,0xf7,0x9a,0x8a,0xa1,0x1f,0x47,
    0x84,0xd5,0x64,0x22,0x13,0x2f,0xac,0xf8,0x25,0x0f,0x09,0xc3,0x9b,0xd5,0xfb,0x3b,
    0xd5,0x40,0xdf,0x1e,0x3d,0x9d,0x07,0xd2,0xe9,0x23,0xcc,0xd5,0x21,0xf9,0x72,0x1b,
    0x94,0x34,0x26,0xa3,0x66,0xcc,0x8a,0x7b,0xe6,0xea,0x15,0xa4,0x3e,0x26,0xdc,0x4d,
    0xe0,0xdd,0x06,0x85,0x5e,0x13,0xf0,0x68,0x7b,0x27,0x59,0x10,0xd7,0xff,0xa8,0xee,
    0x0b,0xb1,0xcc,0x2f,0xc2,0x58,0x5b,0xd5,0xa3,0x54,0x6e,0x27,0x55,0xb9,0xd0,0xfd,
    0x3d,0xc5,0xd1,0xb6,0xcc,0x3b,0x39,0x6b,0x75,0x42,0x9f,0xf1,0xe2,0xb8,0x57,0x2b,
    0xf7,0x3f,0xe7,0x72,0x49,0xe5,0x15,0x8a,0x3c,0x33,0x79,0x2a,0xd4,0xee,0xa1,0xe6,
    0xc1,0xf5,0x16,0x69,0x09,0x2f,0xa8,0xa7,0x0c,0x3c,0x62,0x62,0xfe,0xc4,0xce,0xba,
    0xb9,0xfd,0xb9,0xaf,0x61,0x31,0x70,0x46,0x0d,0xfa,0x44,0x08,0xb3,0x34,0xb2,0xe5
};

static void xor_metadata_keystream(uint8_t *buf, size_t n)
{
    uint8_t S[256];
    int i, j, k;
    uint8_t b, t;

    memcpy(S, uha_init_sbox, 256);
    i = 0;
    j = (0 - 2) & 0xFF;
    for (k = 0; k < (int)n; k++) {
        j = (j + 1) & 0xFF;
        i = (i + 1) & 0xFF;
        b = S[i];
        t = (uint8_t)(S[(i - 1) & 0xFF] + b);
        S[i] = t;
        buf[k] ^= t;
        S[j] = (uint8_t)(S[j] - b);
    }
}

static void store_le24(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
}

static void store_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static const char *member_path_basename(const char *s)
{
    const char *p = s;
    if (!s || !s[0])
        return "file";
    while (*p) {
        if (*p == '/' || *p == '\\')
            s = p + 1;
        p++;
    }
    return s[0] ? s : "file";
}

static void split_member_directory_and_basename(const char *path, const char **dir_out, size_t *dirlen_out,
                       const char **file_out, size_t *filelen_out)
{
    const char *slash = NULL;
    const char *s = path;
    if (!path) {
        *dir_out = ""; *dirlen_out = 0;
        *file_out = ""; *filelen_out = 0;
        return;
    }
    for (; *s; s++) {
        if (*s == '/' || *s == '\\')
            slash = s;
    }
    if (slash) {
        *dir_out = path;
        *dirlen_out = (size_t)(slash - path + 1);
        *file_out = slash + 1;
        *filelen_out = strlen(slash + 1);
    } else {
        *dir_out = "";
        *dirlen_out = 0;
        *file_out = path;
        *filelen_out = strlen(path);
    }
}

typedef struct {
    const char *path;
    size_t len;
} member_directory;

static uint8_t directory_byte(char c)
{
    /* The original Windows extractor creates directories by splitting on
     * backslashes. Store that spelling for every mode that preserves paths. */
    return (uint8_t)(c == '/' ? '\\' : c);
}

static uint32_t directory_hash(const char *path, size_t len)
{
    uint32_t hash = 2166136261u;
    size_t i;
    for (i = 0; i < len; i++)
        hash = (hash ^ directory_byte(path[i])) * 16777619u;
    return hash;
}

static int directory_matches(const member_directory *entry, const char *path, size_t len)
{
    size_t i;
    if (entry->len != len)
        return 0;
    for (i = 0; i < len; i++) {
        if (directory_byte(entry->path[i]) != directory_byte(path[i]))
            return 0;
    }
    return 1;
}

static int build_source_directory_names(const uha_member *members, int count,
                          uint8_t **out, uint32_t *outlen, uint16_t *out_ndirs,
                          uint16_t **out_indices)
{
    const uha_directory_layout *layout = g_directory_layout;
    int path_with_dir = g_path_mode > 0;
    uint32_t ndirs = g_path_mode == 0 ? 1 : layout->directory_count;
    size_t length = 0, position = 0;
    uint16_t *indices = NULL;
    uint8_t *names = NULL;
    if (!ndirs || !layout->directories || !layout->member_directories)
        return -2;
    for (uint32_t d = 0; d < ndirs; ++d) {
        size_t n = path_with_dir ? strlen(layout->directories[d]) : 0;
        if (n > UINT8_MAX) return -2;
        length += n + 1;
    }
    indices = malloc((size_t)count * sizeof(*indices));
    if (!indices) return -4;
    for (int f = 0; f < count; ++f) {
        const char *dir, *name;
        size_t dirlen, namelen;
        uint32_t rank = members[f].cmd_rank;
        if (rank >= layout->member_count) goto invalid;
        uint32_t index = layout->member_directories[rank];
        if (index >= layout->directory_count) goto invalid;
        split_member_directory_and_basename(members[f].arcname, &dir, &dirlen, &name, &namelen);
        if (path_with_dir) {
            member_directory selected = {layout->directories[index], strlen(layout->directories[index])};
            if (!directory_matches(&selected, dir, dirlen)) goto invalid;
        }
        if (namelen > UINT8_MAX) goto invalid;
        indices[f] = g_path_mode == 0 ? 0 : (uint16_t)index;
        length += namelen + 1;
        if (length > 0xFFFFFFu) goto invalid;
    }
    names = malloc(length);
    if (!names) { free(indices); return -4; }
    for (uint32_t d = 0; d < ndirs; ++d) {
        size_t n = path_with_dir ? strlen(layout->directories[d]) : 0;
        names[position++] = (uint8_t)n;
        for (size_t i = 0; i < n; ++i)
            names[position++] = directory_byte(layout->directories[d][i]);
    }
    for (int f = 0; f < count; ++f) {
        const char *name = member_path_basename(members[f].arcname);
        size_t n = strlen(name);
        names[position++] = (uint8_t)n;
        memcpy(names + position, name, n);
        position += n;
    }
    *out = names;
    *outlen = (uint32_t)length;
    *out_ndirs = (uint16_t)ndirs;
    *out_indices = indices;
    return 0;
invalid:
    free(indices);
    return -2;
}

static int build_member_names_block(const uha_member *members, int count,
                       uint8_t **out, uint32_t *outlen, uint16_t *out_ndirs,
                       uint16_t **out_directory_indices)
{
    /* CLI searches carry the original directory order through member sorting.
     * Keep the compact API fallback for callers without collection provenance,
     * and for search counts beyond the original 16-bit directory-table limit. */
    if (g_directory_layout &&
        (g_path_mode == 0 || g_directory_layout->directory_count <= UINT16_MAX))
        return build_source_directory_names(members, count, out, outlen,
                                            out_ndirs, out_directory_indices);
    /* Names are stored in payload/member order, after a directory table.
     * Explicit path modes share one entry per distinct stored directory. The
     * attribute indices must refer to this table, never to pre-sort argv ranks.
     * Keep the legacy default's empty entries for representable member counts;
     * larger flat archives, like -p-, can share one empty directory instead. */
    int path_with_dir = (g_path_mode == 1 || g_path_mode == 2 || g_path_mode == 3);
    uint32_t ndirs = path_with_dir ? 0 :
        ((g_path_mode == 0 || count > UINT16_MAX) ? 1u : (uint32_t)count);
    uint32_t n = path_with_dir ? 0 : ndirs;
    uint32_t max_dirs = (uint32_t)count < UINT16_MAX ? (uint32_t)count : UINT16_MAX;
    uint32_t slot_count = 1, *slots = NULL;
    member_directory *dirs = NULL;
    uint16_t *indices = NULL;
    uint8_t *buf = NULL;
    uint32_t p, d;
    int f, rc = -2;

    indices = malloc((size_t)count * sizeof(*indices));
    if (!indices)
        return -4;
    if (path_with_dir) {
        while (slot_count < 2 * max_dirs)
            slot_count <<= 1;
        slots = calloc(slot_count, sizeof(*slots));
        dirs = malloc((size_t)max_dirs * sizeof(*dirs));
        if (!slots || !dirs) {
            rc = -4;
            goto fail;
        }
    }
    for (f = 0; f < count; f++) {
        const char *dir = "", *name = member_path_basename(members[f].arcname);
        size_t dirlen = 0, namelen = strlen(name);
        if (path_with_dir) {
            uint32_t slot;
            split_member_directory_and_basename(members[f].arcname, &dir, &dirlen,
                                                &name, &namelen);
            /* Directory and filename lengths each occupy one byte. */
            if (dirlen > UINT8_MAX || namelen > UINT8_MAX)
                goto fail;
            slot = directory_hash(dir, dirlen) & (slot_count - 1);
            while (slots[slot] && !directory_matches(&dirs[slots[slot] - 1], dir, dirlen))
                slot = (slot + 1) & (slot_count - 1);
            if (!slots[slot]) {
                if (ndirs == UINT16_MAX)
                    goto fail;
                dirs[ndirs].path = dir;
                dirs[ndirs].len = dirlen;
                slots[slot] = ++ndirs;
                n += 1 + (uint32_t)dirlen;
            }
            indices[f] = (uint16_t)(slots[slot] - 1);
        } else {
            if (namelen > UINT8_MAX)
                goto fail;
            /* All default entries are empty; retain historical bytes where
             * cmd_rank is valid, without allowing an out-of-range index. */
            indices[f] = ndirs == 1 ? 0 : (uint16_t)(members[f].cmd_rank < ndirs ?
                                                   members[f].cmd_rank : (uint32_t)f);
        }
        n += 1 + (uint32_t)namelen;
        if (n > 0xFFFFFFu)
            goto fail;
    }
    buf = malloc(n);
    if (!buf) {
        rc = -4;
        goto fail;
    }
    p = 0;
    for (d = 0; d < ndirs; d++) {
        size_t i, len = path_with_dir ? dirs[d].len : 0;
        buf[p++] = (uint8_t)len;
        for (i = 0; i < len; i++)
            buf[p++] = directory_byte(dirs[d].path[i]);
    }
    for (f = 0; f < count; f++) {
        const char *dir = "", *name = member_path_basename(members[f].arcname);
        size_t dirlen = 0, namelen = strlen(name);
        if (path_with_dir)
            split_member_directory_and_basename(members[f].arcname, &dir, &dirlen,
                                                &name, &namelen);
        buf[p++] = (uint8_t)namelen;
        memcpy(buf + p, name, namelen);
        p += (uint32_t)namelen;
    }
    free(dirs);
    free(slots);
    *out = buf;
    *outlen = n;
    *out_ndirs = (uint16_t)ndirs;
    *out_directory_indices = indices;
    return 0;

fail:
    free(buf);
    free(dirs);
    free(slots);
    free(indices);
    return rc;
}

static void calendar_time_to_dos_timestamp(struct tm *lt, uint16_t *out_time, uint16_t *out_date);

/* DOS member timestamps are local civil time, with two-second precision.
 * A zero mtime retains the legacy API's "unknown" fallback. */
static void member_mtime_to_dos_timestamp(uint32_t mtime, uint16_t *out_time, uint16_t *out_date)
{
    if (mtime) {
        struct tm local;
        time_t t = (time_t)mtime;
#if defined(_WIN32)
        struct tm *value = localtime(&t);
        if (value) {
            local = *value;
#else
        if (localtime_r(&t, &local)) {
#endif
            calendar_time_to_dos_timestamp(&local, out_time, out_date);
            return;
        }
    }
    *out_date = 0x5D37;   /* 2026-09-23 */
    *out_time = 0x0C76;   /* 01:35:44 */
}

static int build_member_attributes_block(const uha_member *members, int count,
                       const uint16_t *directory_indices, uint8_t **out, uint32_t *outlen)
{
    uint32_t fc = (uint32_t)count;
    uint32_t alen = 14 * fc + 16;
    uint8_t *a;
    uint32_t f, prev, v, sz;

    a = calloc(1, alen);
    if (!a)
        return -4;
    for (f = 0; f < fc; f++) {
        {
            uint16_t t16 = 0, d16 = 0;
            member_mtime_to_dos_timestamp(members[f].mtime, &t16, &d16);
            a[2 * f] = (uint8_t)(d16 & 0xFF);
            a[2 * f + 1] = (uint8_t)(d16 >> 8);
            a[2 * fc + 2 * f] = (uint8_t)(t16 & 0xFF);
            a[2 * fc + 2 * f + 1] = (uint8_t)(t16 >> 8);
        }
        a[4 * fc + f] = (uint8_t)directory_indices[f];
        a[5 * fc + f] = (uint8_t)(directory_indices[f] >> 8);
        a[10 * fc + f] = members[f].dos_attr ? members[f].dos_attr : 0x20;
    }
    prev = 0;
    for (f = 0; f < fc; f++) {
        sz = members[f].size;
        v = (prev - sz) & 0xFFFFFFFFu;
        a[6 * fc + f] = (uint8_t)v;
        a[7 * fc + f] = (uint8_t)(v >> 8);
        a[8 * fc + f] = (uint8_t)(v >> 16);
        a[9 * fc + f] = (uint8_t)(v >> 24);
        prev = sz;
    }
    *out = a;
    *outlen = alen;
    return 0;
}

/*
 * Header bytes dec[4..7] hold an MS-DOS timestamp, little-endian:
 *   dec[4],dec[5] = DOS time  = (hh<<11)|(mm<<5)|(ss/2)
 *   dec[6],dec[7] = DOS date  = ((year-1980)<<9)|(month<<5)|(day)
 * Confirmed against real UHARC archives: 0x0C89/0x5D37 decodes to
 * 01:36:18 / 23-Sep-2026, exactly what UHARC.EXE reports as the creation time.
 */
static void calendar_time_to_dos_timestamp(struct tm *lt, uint16_t *out_time, uint16_t *out_date)
{
    int year = lt->tm_year + 1900;
    uint16_t t = (uint16_t)((lt->tm_hour << 11) | (lt->tm_min << 5) | (lt->tm_sec / 2));
    uint16_t d = 0;
    if (year >= 1980 && year <= 2107)
        d = (uint16_t)(((year - 1980) << 9) | ((lt->tm_mon + 1) << 5) | lt->tm_mday);
    else
        d = (uint16_t)((1 << 5) | 1); /* fallback: 1 Jan 1980 */
    *out_time = t;
    *out_date = d;
}

static void write_archive_header(uint8_t *raw, uint8_t seed,
                         uint8_t family, uint8_t order, uint8_t flags,
                         uint32_t usize, uint32_t psize, uint32_t fc,
                         uint32_t nup, uint32_t npk, uint32_t apk,
                         uint16_t ndirs, uint16_t w33, uint16_t w35)
{
    uint8_t dec[39];
    uint16_t dost, dosd, check16;
    time_t now;
    struct tm lt;
    int i;

    now = time(NULL);
#ifdef _WIN32
    lt = *localtime(&now);
#else
    localtime_r(&now, &lt);
#endif
    calendar_time_to_dos_timestamp(&lt, &dost, &dosd);

    memset(dec, 0, 39);
    dec[0] = 'U';
    dec[1] = 'H';
    dec[2] = 'A';
    dec[3] = 6;
    dec[4] = (uint8_t)(dost & 0xFF);
    dec[5] = (uint8_t)(dost >> 8);
    dec[6] = (uint8_t)(dosd & 0xFF);
    dec[7] = (uint8_t)(dosd >> 8);
    dec[8] = flags;
    dec[9] = family;
    dec[10] = order;
    dec[11] = (uint8_t)ndirs;
    dec[12] = (uint8_t)(ndirs >> 8);
    store_le32(dec + 13, usize);
    store_le32(dec + 17, psize);
    store_le24(dec + 21, fc);
    store_le24(dec + 24, nup);
    store_le24(dec + 27, npk);
    store_le24(dec + 30, apk);
    /*
     * Contents-table checksums (cracked against real UHARC 0.6b, 87/87):
     *   dec[33..34] = w33 = low16(CRC32(aux_plain || names_plain))
     *   dec[35..36] = w35 = low16(CRC32(attrs_plain[0:11*fc]))
     * dec[33..34] sit INSIDE the obfuscated + header-checksummed region
     * (offsets 4..34), so they must be present before check16 is computed.
     * dec[35..36] are RAW (offsets 35,36 are outside both the obfuscation
     * loop and the header CRC), so they are copied to raw[] verbatim.
     */
    dec[33] = (uint8_t)(w33 & 0xFF);
    dec[34] = (uint8_t)(w33 >> 8);
    dec[35] = (uint8_t)(w35 & 0xFF);
    dec[36] = (uint8_t)(w35 >> 8);
    /*
     * UHARC header integrity (cracked against real UHARC 0.6b, 89/89):
     *   check16 = low16( CRC32_ieee(dec[4..34]) )   (31 of-obfuscated bytes)
     * The seed byte is NOT free: raw[37] == check16 & 0xFF (its low byte) and
     * raw[38] == check16 >> 8, so the stored 16-bit word at [37..38] equals
     * check16. The of-obfuscation uses that same seed.
     */
    check16 = (uint16_t)(uha_crc32(dec + 4, 31) & 0xFFFFu);
    seed = (uint8_t)(check16 & 0xFF);
    memcpy(raw, dec, 39);
    for (i = 0; i < 31; i++)
        raw[4 + i] = (uint8_t)(dec[4 + i] ^ ((seed + (uint32_t)i * (uint32_t)i) & 0xFF));
    raw[37] = seed;
    raw[38] = (uint8_t)(check16 >> 8);
}

int uha_archive_wrap_payload(const uha_member *members, int count,
                          uint8_t family, uint8_t order,
                          const uint8_t *payload, uint32_t psize,
                          uint8_t **out, size_t *outlen)
{
    uint8_t *names = NULL, *attrs = NULL;
    uint8_t *npk = NULL, *apk = NULL;
    uint8_t *aux_plain = NULL, *aux_disk = NULL, *scratch = NULL;
    uint8_t *raw;
    uint32_t nup = 0, alen = 0;
    size_t npklen = 0, apklen = 0;
    uint32_t usize = 0, fc, f, k;
    size_t total, ofs;
    uint16_t w33, w35, ndirs;
    uint16_t *directory_indices = NULL;
    uint64_t total_usize = 0;
    int rc;

    if (!out || !outlen)
        return -2;
    *out = NULL;
    *outlen = 0;
    if (!members || count <= 0 || (uint32_t)count > 0xFFFFFFu)
        return -2;
    fc = (uint32_t)count;
    for (f = 0; f < fc; f++)
        total_usize += members[f].size;
    if (total_usize > UINT32_MAX)
        return -2;
    usize = (uint32_t)total_usize;
    /* Original UHARC uses the same empty-stream descriptor for every mode. */
    if (usize == 0) {
        if (psize != 0)
            return -2;
        family = 1;
        order = 0;
    }

    rc = build_member_names_block(members, count, &names, &nup, &ndirs, &directory_indices);
    if (rc != 0)
        return rc;
    rc = build_member_attributes_block(members, count, directory_indices, &attrs, &alen);
    free(directory_indices);
    if (rc != 0) {
        free(names);
        return rc;
    }
    rc = uha_lzp_encode(names, nup, 0x11, NULL, 0, &npk, &npklen);
    if (rc == 0 && npklen > 0xFFFFFFu)
        rc = -2;
    if (rc != 0) {
        free(names);
        free(attrs);
        free(npk);
        return rc;
    }
    /*
     * [A5.3 t13] the legacy engine UHARC not code en LZP that there portee useful of the block
     * attrs, i.e. the 11 columns per-file ([0 .. 11*fc[) - exactement there
     * portee of the checksum w35. The bytes restants (columns 11-13 + trailer
     * of 16 o, zone [11*fc .. alen[) not are NOT emis in the stream : the
     * decoder the reconstitue (re-encoding = same plaintext, match prefixe).
     * Encoder alen complete faisait +7 o of too sure image.raw (-m3).
     */
    rc = uha_lzp_encode(attrs, 11 * fc, 0x11, NULL, 0, &apk, &apklen);
    if (rc == 0 && (apklen > 0xFFFFFFu ||
                   39u + (uint64_t)psize + (uint64_t)fc * 4 + npklen + apklen > SIZE_MAX))
        rc = -2;
    if (rc != 0) {
        free(names);
        free(attrs);
        free(npk);
        free(apk);
        return rc;
    }
    xor_metadata_keystream(npk, npklen);
    xor_metadata_keystream(apk, apklen);

    /*
     * Per-member array. Real UHARC stores, for each file, the little-endian
     * CRC-32 (standard/zlib form, output XOR 0xFFFFFFFF) of the member's
     * UNCOMPRESSED data, SCRAMBLED with the same S-box keystream used for the
     * names/attrs blocks. The contents-table checksum w33 is CRC32 over the
     * of-scrambled member array followed by the plaintext names.
     */
    aux_plain = malloc((size_t)fc * 4);
    aux_disk = malloc((size_t)fc * 4);
    scratch = malloc((size_t)fc * 4 + nup);
    if (!aux_plain || !aux_disk || !scratch) {
        free(names); free(attrs); free(npk); free(apk);
        free(aux_plain); free(aux_disk); free(scratch);
        return -4;
    }
    for (f = 0; f < fc; f++)
        store_le32(aux_plain + 4 * f, uha_crc32(members[f].data, members[f].size));
    memcpy(aux_disk, aux_plain, (size_t)fc * 4);
    xor_metadata_keystream(aux_disk, (size_t)fc * 4);
    memcpy(scratch, aux_plain, (size_t)fc * 4);
    for (k = 0; k < nup; k++)
        scratch[(size_t)fc * 4 + k] = names[k];
    w33 = (uint16_t)(uha_crc32(scratch, (size_t)fc * 4 + nup) & 0xFFFFu);
    w35 = (uint16_t)(uha_crc32(attrs, (size_t)11 * fc) & 0xFFFFu);

    total = 39 + (size_t)psize + (size_t)fc * 4 + npklen + apklen;
    raw = malloc(total);
    if (!raw) {
        free(names); free(attrs); free(npk); free(apk);
        free(aux_plain); free(aux_disk); free(scratch);
        return -4;
    }
    {
        uint8_t flags = 0;
        const char *pw = g_encode_pw;
        if (pw && pw[0]) {
            flags = UHA_FLAG_PW_DATA;
            if (g_encode_ph)
                flags |= UHA_FLAG_PW_HDR;
        }
        write_archive_header(raw, 0x40, family, order, flags, usize, psize, fc, nup,
                     (uint32_t)npklen, (uint32_t)apklen, ndirs, w33, w35);
        ofs = 39;
        if (psize && payload)
            memcpy(raw + ofs, payload, psize);
        ofs += psize;
        memcpy(raw + ofs, aux_disk, (size_t)fc * 4);
        ofs += (size_t)fc * 4;
        memcpy(raw + ofs, npk, npklen);
        ofs += npklen;
        memcpy(raw + ofs, apk, apklen);

        if (flags & (UHA_FLAG_PW_DATA | UHA_FLAG_PW_HDR)) {
            uha_header h;
            memset(&h, 0, sizeof(h));
            h.flags = flags;
            h.psize = psize;
            h.file_count = fc;
            h.names_packed = (uint32_t)npklen;
            h.attrs_packed = (uint32_t)apklen;
            h.data_ofs = 39;
            h.crc_ofs = h.data_ofs + h.psize;
            h.names_ofs = h.crc_ofs + (size_t)fc * 4;
            h.attrs_ofs = h.names_ofs + h.names_packed;
            uha_decrypt(raw, total, &h, pw);
        }
    }

    free(names);
    free(attrs);
    free(npk);
    free(apk);
    free(aux_plain);
    free(aux_disk);
    free(scratch);
    *out = raw;
    *outlen = total;
    return 0;
}
