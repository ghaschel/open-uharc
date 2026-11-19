#include "cli_internal.h"
#include "uha.h"
#include "crc32.h"
#include "filter.h"

#include <stdio.h>
#include <string.h>

/* Built-in validation invoked by --selftest and --test. */

static int test_path_safety(void)
{
    /* Safe paths */
    if (!uha_cli_is_safe_relative_path("hello.txt")) return 1;
    if (!uha_cli_is_safe_relative_path("dir/sub/file.bin")) return 1;
    if (!uha_cli_is_safe_relative_path("dir\\sub\\file.bin")) return 1;
    if (!uha_cli_is_safe_relative_path("a/b/../c/file.txt")) return 1;

    /* Unsafe paths */
    if (uha_cli_is_safe_relative_path(NULL)) return 1;
    if (uha_cli_is_safe_relative_path("")) return 1;
    if (uha_cli_is_safe_relative_path("/etc/passwd")) return 1;
    if (uha_cli_is_safe_relative_path("\\windows\\system32")) return 1;
    if (uha_cli_is_safe_relative_path("c:/boot.ini")) return 1;
    if (uha_cli_is_safe_relative_path("D:\\autoexec.bat")) return 1;
    if (uha_cli_is_safe_relative_path("../evil.txt")) return 1;
    if (uha_cli_is_safe_relative_path("..\\evil.txt")) return 1;
    if (uha_cli_is_safe_relative_path("dir/../../evil.txt")) return 1;
    if (uha_cli_is_safe_relative_path("dir\\..\\..\\evil.txt")) return 1;

    return 0;
}

/* --------------------------------------------------------------------------
 * Built-in self tests
 * -------------------------------------------------------------------------- */
int uha_cli_run_selftests(void)
{
    printf("Running UHARC built-in self-tests...\n");

    /* CRC32 check */
    {
        const char *t = "123456789";
        uint32_t c = uha_crc32((const uint8_t *)t, 9);
        if (c != 0xCBF43926u) {
            fprintf(stderr, "FAIL: CRC32 check failed (expected 0xCBF43926, got 0x%08X)\n", c);
            return 1;
        }
        printf("  [OK] CRC32 self-test passed (0x%08X)\n", c);
    }

    /* Header signature & checksum check */
    {
        uha_header h;
        uint8_t dummy[39];
        uint16_t check16;
        int k;

        memset(dummy, 0, sizeof(dummy));
        memcpy(dummy, "UHA", 3);
        dummy[3] = 0x06;
        check16 = (uint16_t)(uha_crc32(dummy + 4, 31) & 0xFFFFu);
        for (k = 0; k < 31; k++)
            dummy[4 + k] ^= (uint8_t)(((check16 & 0xFFu) + (uint32_t)k * (uint32_t)k) & 0xFFu);
        dummy[37] = (uint8_t)(check16 & 0xFFu);
        dummy[38] = (uint8_t)(check16 >> 8);
        if (uha_parse_header(dummy, sizeof(dummy), &h) != 0) {
            fprintf(stderr, "FAIL: uha_parse_header dummy test failed\n");
            return 1;
        }
        dummy[37] ^= 1;
        if (uha_parse_header(dummy, sizeof(dummy), &h) == 0) {
            fprintf(stderr, "FAIL: uha_parse_header accepted corrupted check16\n");
            return 1;
        }
        dummy[37] ^= 1;
        dummy[3] = 0x05;
        if (uha_parse_header(dummy, sizeof(dummy), &h) == 0) {
            fprintf(stderr, "FAIL: uha_parse_header accepted bad version\n");
            return 1;
        }
        {
            uint8_t dummy4[UHA_HDR_LEN_V4];
            uint16_t chk4;
            memset(dummy4, 0, sizeof(dummy4));
            memcpy(dummy4, "UHA", 3);
            dummy4[3] = 0x04;
            chk4 = (uint16_t)(uha_crc32(dummy4 + 4, 36) & 0xFFFFu);
            for (k = 0; k < 36; k++)
                dummy4[4 + k] ^= (uint8_t)(((chk4 & 0xFFu) + (uint32_t)k * (uint32_t)k) & 0xFFu);
            dummy4[42] = (uint8_t)(chk4 & 0xFFu);
            dummy4[43] = (uint8_t)(chk4 >> 8);
            if (uha_parse_header(dummy4, sizeof(dummy4), &h) != 0 || h.version != 4) {
                fprintf(stderr, "FAIL: uha_parse_header v0.4 test failed\n");
                return 1;
            }
            dummy4[42] ^= 1;
            if (uha_parse_header(dummy4, sizeof(dummy4), &h) == 0) {
                fprintf(stderr, "FAIL: uha_parse_header accepted corrupted v0.4 check16\n");
                return 1;
            }
        }
        printf("  [OK] Header parser & checksum self-test passed (v0.6 & v0.4)\n");
    }

    /* EXE & Multimedia pre-filter roundtrip check */
    {
        uint8_t ref[4096], work[4096];
        int swap, k;

        for (k = 0; k < (int)sizeof(ref); k++)
            ref[k] = (uint8_t)((k * 37 + 13) & 0xFF);
        ref[0] = 'M'; ref[1] = 'Z';
        ref[6] = 0x10; ref[7] = 0x00;
        ref[0x18] = 0x40; ref[0x19] = 0x00;
        for (k = 0; k < 16; k++) {
            uint16_t off = (uint16_t)(k * 17);
            uint16_t seg = (uint16_t)(k / 2);
            ref[0x40 + k * 4] = (uint8_t)(off & 0xFF);
            ref[0x40 + k * 4 + 1] = (uint8_t)(off >> 8);
            ref[0x40 + k * 4 + 2] = (uint8_t)(seg & 0xFF);
            ref[0x40 + k * 4 + 3] = (uint8_t)(seg >> 8);
        }
        ref[200] = 0xE8; ref[201] = 0x00; ref[202] = 0x02; ref[203] = 0x00; ref[204] = 0x00;
        ref[300] = 0xE9; ref[301] = 0xB0; ref[302] = 0xFF; ref[303] = 0xFF; ref[304] = 0xFF;
        ref[400] = 0xE8; ref[401] = 0x10; ref[402] = 0x20; ref[403] = 0x34; ref[404] = 0x12;
        ref[500] = 0xE8; ref[501] = (uint8_t)((0x2010 + 400 - 500) & 0xFF);
        ref[502] = (uint8_t)(((0x2010 + 400 - 500) >> 8) & 0xFF);
        ref[503] = 0x56; ref[504] = 0x78;
        ref[600] = 0xE8; ref[601] = 0x00; ref[602] = 0x80; ref[603] = 0x99; ref[604] = 0x88;

        for (swap = 0; swap <= 1; swap++) {
            memcpy(work, ref, sizeof(ref));
            if (!uha_apply_forward_filter(work, (uint32_t)sizeof(work), swap) ||
                !uha_restore_filter(work, (uint32_t)sizeof(work), swap) ||
                memcmp(work, ref, sizeof(ref)) != 0) {
                fprintf(stderr, "FAIL: EXE filter roundtrip failed (swap=%d)\n", swap);
                return 1;
            }
        }

        memset(ref, 0, sizeof(ref));
        ref[0] = 'B'; ref[1] = 'M';
        ref[26] = 1; ref[28] = 24;
        for (k = 36; k < 2048; k++)
            ref[k] = (uint8_t)((k * 5 + (k / 3)) & 0xFF);
        memcpy(work, ref, 2048);
        uha_apply_forward_multimedia(work, 2048);
        uha_restore_multimedia(work, 2048);
        if (memcmp(work, ref, 2048) != 0) {
            fprintf(stderr, "FAIL: BMP multimedia filter roundtrip failed\n");
            return 1;
        }

        memset(ref, 0, sizeof(ref));
        memcpy(ref, "RIFF\0\0\0\0WAVEfmt ", 16);
        ref[20] = 1; ref[22] = 2; ref[34] = 16;
        for (k = 36; k < 2048; k++)
            ref[k] = (uint8_t)((k * 11) & 0xFF);
        memcpy(work, ref, 2048);
        uha_apply_forward_multimedia(work, 2048);
        uha_restore_multimedia(work, 2048);
        if (memcmp(work, ref, 2048) != 0) {
            fprintf(stderr, "FAIL: WAV multimedia filter roundtrip failed\n");
            return 1;
        }
        printf("  [OK] EXE & multimedia filter self-test passed\n");
    }

    /* Path traversal safety check */
    {
        if (test_path_safety() != 0) {
            fprintf(stderr, "FAIL: Path traversal safety self-test failed\n");
            return 1;
        }
        printf("  [OK] Path traversal safety self-test passed\n");
    }

    printf("All built-in self-tests passed successfully.\n");
    return 0;
}
