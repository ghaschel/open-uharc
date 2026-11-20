/* Test-only copies of the frozen C codecs under distinct symbols. */
#define uha_crc32 c_reference_crc32
#define uha_crc32_update c_reference_crc32_update
#define uha_crc32_uharc c_reference_crc32_uharc
#define uha_rle_encode c_reference_rle_encode
#define uha_rle_decode c_reference_rle_decode
#include "crc32.c"
#include "rle.c"
