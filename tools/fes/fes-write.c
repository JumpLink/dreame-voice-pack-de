/* Staged FES writer. Sends only what is named on the command line:
 *   part <sector> <maxsectors> <file>   FLASH-tag write of <file> at <sector>, then on-device checksum verify
 *   boot1 <file> / boot0 <file>         bootloader download (the device's U-Boot places it)
 * Never sends MBR or ERASE tags, so the device never erases or repartitions. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "libefex.h"
#include "efex-common.h"

#define VALID 0x6a617603u
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static char *slurp(const char *p, size_t *n) {
	FILE *f = fopen(p, "rb"); if (!f) { perror(p); exit(2); }
	fseek(f, 0, SEEK_END); *n = ftell(f); rewind(f);
	char *b = calloc(1, *n + 512); if (fread(b, 1, *n, f) != *n) exit(2); fclose(f); return b;
}
static uint32_t add_sum(const char *d, size_t n) {
	uint32_t s = 0, v; size_t i;
	for (i = 0; i + 4 <= n; i += 4) { memcpy(&v, d + i, 4); s += v; }
	v = 0; memcpy(&v, d + i, n - i); return s + v;
}
#define CHK(x, what) do { int r_ = (x); if (r_ != EFEX_ERR_SUCCESS) { fprintf(stderr, "FAIL %s: %s\n", what, sunxi_efex_strerror(r_)); goto out; } } while (0)

int main(int argc, char **argv) {
	struct sunxi_efex_ctx_t ctx = {0};
	int rc = 1, flash_on = 0; uint32_t st = 0; double t0 = now();
	if (sunxi_scan_usb_device(&ctx) != EFEX_ERR_SUCCESS || sunxi_usb_init(&ctx) != EFEX_ERR_SUCCESS) { fprintf(stderr, "no device\n"); return 2; }
	CHK(sunxi_efex_init(&ctx), "efex init");
	if ((int) sunxi_efex_get_device_mode(&ctx) != 2) { fprintf(stderr, "not in FES mode\n"); goto out; }
	CHK(sunxi_efex_fes_query_storage(&ctx, &st), "query storage");
	for (int i = 1; i < argc;) {
		size_t n; char *b;
		if (!strcmp(argv[i], "verify") && i + 2 < argc) {
			uint32_t sec = strtoul(argv[i + 1], NULL, 0);
			b = slurp(argv[i + 2], &n);
			if (!flash_on) { CHK(sunxi_efex_fes_flash_set_onoff(&ctx, &st, 1), "flash on"); flash_on = 1; }
			struct sunxi_fes_verify_resp_t v = {0};
			CHK(sunxi_efex_fes_verify_value(&ctx, sec, n, &v), "verify value");
			uint32_t want = add_sum(b, n);
			int ok = v.flag == VALID && (uint32_t) v.media_crc == want;
			printf("verify 0x%x: local=%08x device=%08x %s\n", sec, want, (uint32_t) v.media_crc, ok ? "OK" : "MISMATCH");
			if (!ok) goto out;
			free(b); i += 3; continue;
		}
		if (!strcmp(argv[i], "part") && i + 3 < argc) {
			uint32_t sec = strtoul(argv[i + 1], NULL, 0), max = strtoul(argv[i + 2], NULL, 0);
			b = slurp(argv[i + 3], &n);
			if ((n + 511) / 512 > max) { fprintf(stderr, "FAIL %s larger than partition\n", argv[i + 3]); goto out; }
			if (!flash_on) { CHK(sunxi_efex_fes_flash_set_onoff(&ctx, &st, 1), "flash on"); flash_on = 1; }
			double t = now();
			CHK(sunxi_efex_fes_down(&ctx, b, (ssize_t) ((n + 511) & ~511u), sec, SUNXI_EFEX_FLASH_TAG), "flash write");
			struct sunxi_fes_verify_resp_t v = {0};
			CHK(sunxi_efex_fes_verify_value(&ctx, sec, n, &v), "verify value");
			uint32_t want = add_sum(b, n);
			printf("part 0x%x %s: %zu bytes in %.1fs, sum local=%08x device=%08x %s (t+%.0fs)\n", sec, argv[i + 3], n, now() - t,
			       want, (uint32_t) v.media_crc, (v.flag == VALID && (uint32_t) v.media_crc == want) ? "OK" : "MISMATCH", now() - t0);
			if (v.flag != VALID || (uint32_t) v.media_crc != want) goto out;
			free(b); i += 4;
		} else if ((!strcmp(argv[i], "boot1") || !strcmp(argv[i], "boot0")) && i + 1 < argc) {
			int is0 = argv[i][4] == '0';
			if (flash_on) { CHK(sunxi_efex_fes_flash_set_onoff(&ctx, &st, 0), "flash off"); flash_on = 0; }
			b = slurp(argv[i + 1], &n);
			CHK(sunxi_efex_fes_down(&ctx, b, (ssize_t) n, 0, is0 ? SUNXI_EFEX_BOOT0_TAG : SUNXI_EFEX_BOOT1_TAG), argv[i]);
			struct sunxi_fes_verify_resp_t v = {0};
			CHK(sunxi_efex_fes_verify_status(&ctx, is0 ? SUNXI_EFEX_BOOT0_TAG : SUNXI_EFEX_BOOT1_TAG, &v), "verify status");
			printf("%s %s: %zu bytes, flag=%08x last_err=%d %s (t+%.0fs)\n", argv[i], argv[i + 1], n, v.flag, v.media_crc,
			       (v.flag == VALID && v.media_crc == 0) ? "OK" : "FAILED", now() - t0);
			if (v.flag != VALID || v.media_crc != 0) goto out;
			free(b); i += 2;
		} else { fprintf(stderr, "bad argument %s\n", argv[i]); goto out; }
	}
	rc = 0;
out:
	if (flash_on && sunxi_efex_fes_flash_set_onoff(&ctx, &st, 0) != EFEX_ERR_SUCCESS) { fprintf(stderr, "FAIL flash off (data may be unflushed)\n"); rc = 1; }
	printf("done rc=%d after %.0fs\n", rc, now() - t0);
	sunxi_usb_exit(&ctx);
	return rc;
}
