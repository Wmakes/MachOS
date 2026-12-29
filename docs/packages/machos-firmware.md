# machos-firmware package

MachOS ships this removable package with the system. It contains firmware for
the Realtek RTL8125B Ethernet controller under `/usr/lib/firmware/realtek/`.
The driver checks the file size and SHA-256 digest before programming the card.

To remove the package, run `mpm remove machos-firmware` as root. The card keeps
working until reboot. At the next boot the driver skips the card if the file is
missing or invalid. To restore support, install `machos-firmware` and reboot.

On an older installation that used embedded firmware, install the package for
the new release before rebooting into the new kernel. A development disk
refresh restores the stock packages. The rescue image has its own copy.

The firmware is distributed under the terms in `rtl8125b.LICENSE`. The driver
notice is in `/usr/share/licenses/rtl8125/LICENSE`. When adding firmware, place
the data and its redistribution notice together under `/usr/lib/firmware/` in
a vendor directory. The stock package includes that tree automatically.
