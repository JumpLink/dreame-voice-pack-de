# Unbricking a Dreame Z10 Pro (`p2028`) over FEL/FES from Linux

How a Z10 Pro with an erased NAND came back to stock firmware, using three small programs on a Linux
host and no vendor flashing suite. Everything here was measured on one unit; treat it as a field
report, not as a guide that is safe for other models.

**Who did what.** Two AI coding agents did this recovery, including the OpenixCLI run that erased
the chip: mostly Kimi K3.1 Pro at the start, then Claude. Claude wrote these notes and put the
programs in [`tools/fes`](../tools/fes) into shape. I supervised and handled the hardware (UART,
USB, FEL mode). See also
[rooting-z10-pro.md](rooting-z10-pro.md#rooting-a-dreame-z10-pro-p2028-field-notes).

**Use only files of the exact model.** A factory image of another robot will not do, and the
calibration and identity partitions (`private`, `misc`) belong to one robot only.

## Starting point

A failed root install (see [rooting-z10-pro.md](rooting-z10-pro.md)) left rooted boot and rootfs
images under an unpatched U-Boot. The robot rejected the rootfs and fell into a reboot loop. The
bootloader itself was intact. The gentle repair would have been to rewrite the root filesystems, or
just the U-Boot environment.

What you need:

- UART console and the micro-USB port of the breakout board, as for rooting.
- A factory image for exactly this model and firmware (Allwinner IMAGEWTY format), unpacked with
  `awimage` from awutils. It is not linked or redistributed here.
- [libefex](https://github.com/YuzukiTsuru/libefex) and the tools in [`tools/fes`](../tools/fes).

## Hardware facts

- SoC ID `0x1855` (Allwinner A133/MR813 family, `sun50iw10`), 512 MiB DDR3, raw NAND.
- Secure boot is enabled (`secure enable bit: 1`), so the bootloader pair is `toc0.fex`/`toc1.fex`,
  not `boot0_nand.fex`/`boot_package.fex`.
- BootROM FEL enumerates as `1f3a:efe8`, full-speed. The factory U-Boot in FES mode keeps the USB
  ID but is high-speed with `bcdDevice=ff.ff`. That difference tells the two apart.
- Without a bootloader the robot enters BootROM FEL by itself.
- UART0: 115200 baud.

Partition table of the factory image, in 512-byte sectors:

| Partition | Start | Size | Image file |
|-----------|-------|------|------------|
| `boot-resource` | 0x400 | 0x200 | `boot-resource.fex` |
| `env` | 0x600 | 0x400 | `env.fex` |
| `env-redund` | 0xa00 | 0x400 | `env.fex` |
| `boot1` | 0xe00 | 0x6000 | `boot.fex` |
| `rootfs1` | 0x6e00 | 0x16000 | `rootfs.fex` |
| `boot2` | 0x1ce00 | 0x6000 | `boot.fex` |
| `rootfs2` | 0x22e00 | 0x16000 | `rootfs.fex` |
| `private` | 0x38e00 | 0x400 | identity, **never write** |
| `misc` | 0x39200 | 0x1000 | calibration, **never write** |
| `pstore` | 0x3a200 | 0x400 | |
| `UDISK` | 0x3a600 | rest | `/data` |

Take the numbers from your own image's `sys_partition.fex`; do not trust this table blindly.

## The incident: a "partition" flash erased the chip

`openixcli flash --mode partition --partitions rootfs1,rootfs2` (OpenixCLI `fc72c94`) did not touch
only those two partitions. It downloaded the MBR as in a full flash, and in `partition` mode it sent
no erase flag. The factory U-Boot then used its default `eraseflag = 1`: it erased the chip
including the boot blocks, rewrote the partition table and wrote `private` and `misc` back from RAM.
The first partition write was cut off shortly after (see the 180 s trap below). Result: no
bootloader, no environment, no kernel, no rootfs.

The lesson is about the protocol more than about one tool: **in Allwinner FES, the MBR download is
what triggers the erase** (`dram_data_recv_finish` → `sunxi_sprite_erase_flash` in the vendor
U-Boot). A recovery that must keep the flash never sends the MBR tag (`0x7f01`).

`private` and `misc` survived. Read back over FES, every file in them was bit-identical to the
backup taken before rooting. Take that backup; it is the only way to know.

## Entering FES from BootROM FEL (RAM only)

`fes-enter` loads the factory image's own loader and U-Boot into RAM. Nothing is written to flash.
The order matters:

1. Clear the DRAM parameter block at the loader's return address (`0x28340`, read from `fes1.fex`
   offset `0x1c`), write `fes1.fex` to its run address `0x28000` (offset `0x20`), execute it, and
   wait until the first word at the return address turns non-zero.
2. Write `sunxi.fex` (device tree) to `0x4a200000`, `config.fex` to `0x4a300000`, `board.fex` to
   `0x4a380000`.
3. Write `u-boot.fex` to `0x4a000000` with **byte `0xe0` set to `0x10`** (work mode "USB product";
   unpatched it boots normally and ignores the host), then execute `0x4a000000`.

UART then shows `sunxi work mode=0x10`, `run usb efex`, `usb init ok`, and the device re-enumerates
high-speed about 16 s after power-on.

## Three traps

- **The robot power-cycles every 180 s while no Linux is running, and stays off for 31 s.** The
  timing is measured; that the MCU's watchdog causes it is an assumption. Anything longer than one
  window is cut mid-transfer and looks like a USB fault (`USB transfer failed`). Start each session
  right after a power-on. `session.sh` waits for one.
- **Starting the factory U-Boot earlier than about 10 s after power-on hangs it** right after
  `secure enable bit: 1`, at the PMU probe. Wait 10 s in FEL first.
- **Loading the same files with `sunxi-fel` gave a U-Boot whose USB never answered** (descriptor
  read errors on the host). `sunxi-fel` first applies its secure-boot monitor workaround for this
  SoC; the plain FEL sequence through libefex does not, and works. FELix did not speak this chip's
  FES in our tests.

## The reflash

Three programs against libefex, each doing one thing:

| Tool | Does | Writes flash |
|------|------|--------------|
| `fes-enter` | the RAM sequence above | no |
| `fes-probe` | link test (64 KiB DRAM round trips), then reads sectors into files | no |
| `fes-write` | writes or verifies exactly what the command line names | only that |

None of them ever sends the MBR or the erase tag.

Order used, each step checked before the next:

1. **Read first.** `fes-probe` link test, then read `private` and `misc` and compare them with the
   backup.
2. **Partitions**, with the FLASH tag (`0x8000`), addressed by sector: `boot-resource`, `env`,
   `env-redund`, `boot1`, `rootfs1`, `boot2`, `rootfs2`.
3. **Verify in a fresh session** after a power cycle: every written partition against the image,
   plus `private` and `misc` against their read-back.
4. **Bootloader last**: BOOT1 tag (`0x7f02`) with `toc1.fex`, then BOOT0 tag (`0x7f03`) with
   `toc0.fex`. The U-Boot places both itself. UART confirms with `burn sboot ok, set secure bit`.

Writing the bootloader last keeps every step repeatable: as long as it is missing, the robot returns
to FEL by itself.

```sh
make -C tools/fes LIBEFEX=/path/to/libefex
D=/path/to/unpacked-image; DEV=/sys/bus/usb/devices/1-3     # your USB port
S=tools/fes/session.sh

$S $D $DEV part 0x400 0x200 $D/boot-resource.fex part 0x600 0x400 $D/env.fex \
           part 0xa00 0x400 $D/env.fex part 0xe00 0x6000 $D/boot.fex
$S $D $DEV part 0x6e00 0x16000 $D/rootfs.fex part 0x1ce00 0x6000 $D/boot.fex \
           part 0x22e00 0x16000 $D/rootfs.fex
$S $D $DEV verify 0x400 $D/boot-resource.fex verify 0x600 $D/env.fex verify 0xa00 $D/env.fex \
           verify 0xe00 $D/boot.fex verify 0x6e00 $D/rootfs.fex \
           verify 0x1ce00 $D/boot.fex verify 0x22e00 $D/rootfs.fex
$S $D $DEV boot1 $D/toc1.fex boot0 $D/toc0.fex
```

Details that matter:

- Flash writes sit between `flash_set_on` and `flash_set_off`; the off call flushes the NAND layer.
- `verify_value` returns a 32-bit additive sum over the given byte length, computed on the device.
  It equals the matching `V*.fex` file in the image (stored little-endian). `fes-write` stops at the
  first mismatch.
- The bootloader download is acknowledged through `verify_status`: flag `0x6a617603` and error `0`.
- Speed was about 5 MB/s, so the whole image fits into one 180 s window with room to spare.
- NAND bad-block and ECC messages during the U-Boot's scan are normal as long as `nftl ok!` follows.
- The host needs access to the USB device, for example through a udev rule for `1f3a:efe8`.

After the next power cycle the robot booted stock firmware and opened its setup access point, and
the 180 s power cycle stopped. Rooting then worked on the second attempt.

## Alternative

On Windows, PhoenixSuit with the same factory image is the usual route. Answer **no** when it asks
whether to format, for the reason described under the incident.
