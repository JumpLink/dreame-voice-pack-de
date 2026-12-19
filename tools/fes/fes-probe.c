/* Read-only FES probe: link test via DRAM round trips, then reads flash sectors to a file.
 * Never sends MBR/ERASE/BOOT tags and never writes with the FLASH tag. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "libefex.h"
#include "efex-common.h"

#define CHK(x, what) do { int r_ = (x); if (r_ != EFEX_ERR_SUCCESS) { fprintf(stderr, "FAIL %s: %s\n", what, sunxi_efex_strerror(r_)); goto out; } } while (0)

int main(int argc, char **argv) {
	struct sunxi_efex_ctx_t ctx = {0};
	int rc = 1;
	int loops = argc > 1 ? atoi(argv[1]) : 64;
	if (sunxi_scan_usb_device(&ctx) != EFEX_ERR_SUCCESS) { fprintf(stderr, "no device\n"); return 2; }
	if (sunxi_usb_init(&ctx) != EFEX_ERR_SUCCESS) { fprintf(stderr, "usb init failed\n"); return 2; }
	CHK(sunxi_efex_init(&ctx), "efex init");
	printf("mode=%d\n", (int) sunxi_efex_get_device_mode(&ctx));
	uint32_t st = 0;
	CHK(sunxi_efex_fes_query_storage(&ctx, &st), "query storage");
	printf("storage=%u\n", st);

	static char a[65536], b[65536];
	for (int i = 0; i < loops; i++) {
		for (size_t k = 0; k < sizeof a; k++) a[k] = (char) rand();
		CHK(sunxi_efex_fes_down(&ctx, a, sizeof a, 0x50000000, SUNXI_EFEX_DRAM_TAG), "dram down");
		CHK(sunxi_efex_fes_up(&ctx, b, sizeof b, 0x50000000, SUNXI_EFEX_DRAM_TAG), "dram up");
		if (memcmp(a, b, sizeof a)) { fprintf(stderr, "FAIL compare at loop %d\n", i); goto out; }
	}
	printf("link test ok: %d x 64KiB round trips\n", loops);

	/* argv: loops [start_sector nsectors outfile]... */
	for (int i = 2; i + 2 < argc; i += 3) {
		uint32_t start = strtoul(argv[i], NULL, 0), n = strtoul(argv[i + 1], NULL, 0);
		CHK(sunxi_efex_fes_flash_set_onoff(&ctx, &st, 1), "flash on");
		char *buf = malloc((size_t) n * 512);
		int r = sunxi_efex_fes_up(&ctx, buf, (ssize_t) n * 512, start, SUNXI_EFEX_FLASH_TAG);
		if (r != EFEX_ERR_SUCCESS) { fprintf(stderr, "FAIL flash read: %s\n", sunxi_efex_strerror(r)); free(buf); goto out; }
		FILE *f = fopen(argv[i + 2], "wb");
		if (!f) { perror("fopen"); free(buf); goto out; }
		fwrite(buf, 512, n, f); fclose(f); free(buf);
		printf("read %u sectors from 0x%x -> %s\n", n, start, argv[i + 2]);
		CHK(sunxi_efex_fes_flash_set_onoff(&ctx, &st, 0), "flash off");
	}
	rc = 0;
out:
	sunxi_usb_exit(&ctx);
	return rc;
}
