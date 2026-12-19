# Rooting a Dreame Z10 Pro (`p2028`): field notes

Notes from rooting two Z10 Pro units with [Valetudo](https://valetudo.cloud) over the UART shell
route. They add to [Valetudo's Dreame guide](https://valetudo.cloud/pages/installation/dreame), they
do not replace it: read that page first, and where the two differ, the page wins.

One of the two installs went wrong and left the robot unbootable. What broke and how it came back is
in [recovery-fel-fes.md](recovery-fel-fes.md).

**Who did what.** I rooted the first unit by hand, following the Valetudo guide. For the second unit
I had AI coding agents do the install: an agent wrote and ran the install script, and that script
did not check that `patchBL` ran. The recovery was done by two agents, mostly Kimi K3.1 Pro at the
start and then Claude; Claude wrote these notes and put the tools in [`tools/fes`](../tools/fes)
into shape. I supervised and handled the hardware (UART, USB stick, FEL mode).

## Wiring

- Use the **SoC Breakout** column of the breakout board (`BSel RX TX GND ID D+ D- VBUS`), not the
  MCU Breakout.
- Only `RX`, `TX` and `GND` carry wires, crossed to the adapter's `TXD`, `RXD` and `GND`. `BSel` and
  `ID` stay empty, the adapter's voltage output stays free.
- Empty console: swap `RX` and `TX`. Random characters: wrong voltage or baud rate (115200).

## Getting the root shell

1. Open the console first, then hold POWER for 3 s. The log shows
   `chpasswd: password for 'root' changed`.
2. Set the OTG-ID jumper and plug in the USB stick (MBR, one FAT32 partition).
3. After about 20 s `p2028_release login:` appears.

Things that cost time:

- **A running robot switches off on a POWER press.** If the console goes quiet after
  `Requesting system poweroff`, press again.
- **The login prompt only shows up when the robot sees the stick.** No prompt after a reboot: pull
  the stick, wait two seconds, plug it in again.
- **Each re-plug of the stick starts another login on the same serial console.** Two shells then
  share the keystrokes and commands arrive garbled. Reboot and plug the stick once.

## Take the backup over the console

The backup of `/mnt/private` and `/mnt/misc` is only about 50 KB, so it fits through the serial line
and the computer never has to join the robot's Wi-Fi:

```sh
tar cf /tmp/backup.tar /mnt/private/ /mnt/misc/ /etc/OTA_Key_pub.pem /etc/publickey.pem
```

Print it with `base64` between two marker lines, decode it on the host and compare the MD5 sum with
the robot's. The backup holds the identity and calibration of this one robot: keep it private, and
never restore it to another unit.

## Install from the USB stick instead of over Wi-Fi

The guide transfers the firmware package through the robot's access point. That takes the computer
off its own network for the critical part. The stick that opens the root shell works as well:

1. Copy the Dustfab tarball and a file with its MD5 sum onto the stick, then plug it into the robot.
   The stock system mounts it at `/tmp/udisk-sda1`.
2. **Unplug the micro-USB cable to the computer while the stick is in.** With the cable attached the
   stick reset on every larger read (`reset high-speed USB device`, I/O errors); without it the
   package read back with the right checksum.
3. On the robot:

   ```sh
   cp /tmp/udisk-sda1/fw.tgz /tmp/ && cd /tmp && md5sum fw.tgz     # compare with the build's sum
   mkdir /tmp/fw && cd /tmp/fw && tar -xzf /tmp/fw.tgz && rm /tmp/fw.tgz
   md5sum -c firmware.md5sum
   test -x ./patchBL.sh && echo PATCHBL_X
   ./install.sh
   ```

## The one check that matters: `patchBL`

`install.sh` runs the bootloader patch only if `patchBL.sh` is executable. If it is not, the script
**skips the patch without an error and still writes the rooted boot and rootfs images**. The
unpatched stock U-Boot then rejects the unsigned rootfs (`sunxi verify rootfs fail, reboot`) and the
robot no longer boots.

That is how the first install on the second unit failed: the agent's script copied the files one by
one over HTTP instead of extracting the tarball on the robot, so the execute bits were gone, and it
never looked for the `patchBL:` lines.

- Extract the tarball **on the robot** with `tar -xzf`. Do not copy the files individually.
- Before `Start installation`, the log must show the `patchBL:` lines:

  ```
  patchBL: boot_normal does not contain expected uboot patch
  patchBL: Adding uboot patch
  patchBL: Current uboot version matches expected uboot version
  ```

- Afterwards `fw_printenv boot_normal` contains the patch:

  ```
  boot_normal=sunxi_flash read 45000000 ${boot_partition}; mw.w 7ff14d9c e053; bootm 45000000
  ```

  The address belongs to U-Boot `2018.05-g49bcd59` of this model. Never copy it to another model or
  U-Boot version; `patchBL.sh` checks the version for that reason.

## Moving the robot to another Wi-Fi

The robot does not have to stay on the network it was set up in. Do not count on it opening its
setup access point by itself when the old network is gone. Press and hold the **two outer buttons**
until it talks: that resets the Wi-Fi, and the access point (`192.168.5.1`) is back. Without a
configured Wi-Fi the access point also switches itself off 30 minutes after boot; the same press
brings it back. Leave the separate `reset` button under the lid alone: it is the factory reset.
