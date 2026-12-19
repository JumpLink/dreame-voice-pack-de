/* RAM-only: bring a BootROM-FEL device into the factory U-Boot's FES mode, the way OpenixCLI does
 * (no sunxi-fel secure-monitor workaround). Writes nothing to flash. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "libefex.h"
#include "efex-common.h"
#include "efex-fel.h"

static char *slurp(const char *p, size_t *n) {
	FILE *f = fopen(p, "rb"); if (!f) { perror(p); exit(2); }
	fseek(f, 0, SEEK_END); *n = ftell(f); rewind(f);
	char *b = malloc(*n); if (fread(b, 1, *n, f) != *n) exit(2); fclose(f); return b;
}
#define CHK(x, what) do { int r_ = (x); if (r_ != EFEX_ERR_SUCCESS) { fprintf(stderr, "FAIL %s: %s\n", what, sunxi_efex_strerror(r_)); return 1; } } while (0)

int main(int argc, char **argv) {
	if (argc != 6) { fprintf(stderr, "usage: fes-enter fes1 uboot(workmode patched) dtb sysconfig boardcfg\n"); return 2; }
	struct sunxi_efex_ctx_t ctx = {0};
	if (sunxi_scan_usb_device(&ctx) != EFEX_ERR_SUCCESS || sunxi_usb_init(&ctx) != EFEX_ERR_SUCCESS) { fprintf(stderr, "no device\n"); return 2; }
	CHK(sunxi_efex_init(&ctx), "efex init");
	printf("mode=%d\n", (int) sunxi_efex_get_device_mode(&ctx));
	size_t n; char *b;
	uint32_t run, ret, dram[34] = {0};
	b = slurp(argv[1], &n); memcpy(&ret, b + 0x1c, 4); memcpy(&run, b + 0x20, 4);
	printf("fes1 run=0x%x ret=0x%x\n", run, ret);
	CHK(sunxi_efex_fel_write(&ctx, ret, (char *) dram, sizeof dram), "clear dram param");
	CHK(sunxi_efex_fel_write(&ctx, run, b, n), "write fes1");
	CHK(sunxi_efex_fel_exec(&ctx, run), "exec fes1");
	int ok = 0;
	for (int i = 0; i < 30 && !ok; i++) {
		sleep(1);
		if (sunxi_efex_fel_read(&ctx, ret, (char *) dram, sizeof dram) == EFEX_ERR_SUCCESS && dram[0]) ok = 1;
	}
	if (!ok) { fprintf(stderr, "FAIL dram init flag\n"); return 1; }
	printf("dram init flag=%u\n", dram[0]);
	const uint32_t base = 0x4a000000;
	b = slurp(argv[3], &n); CHK(sunxi_efex_fel_write(&ctx, base + 0x200000, b, n), "write dtb");
	b = slurp(argv[4], &n); CHK(sunxi_efex_fel_write(&ctx, base + 0x300000, b, n), "write sysconfig");
	b = slurp(argv[5], &n); CHK(sunxi_efex_fel_write(&ctx, base + 0x380000, b, n), "write boardcfg");
	b = slurp(argv[2], &n);
	if ((unsigned char) b[0xe0] != 0x10) { fprintf(stderr, "uboot work mode not 0x10\n"); return 2; }
	CHK(sunxi_efex_fel_write(&ctx, base, b, n), "write uboot");
	CHK(sunxi_efex_fel_exec(&ctx, base), "exec uboot");
	printf("u-boot started\n");
	sunxi_usb_exit(&ctx);
	return 0;
}
