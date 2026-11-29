# nuttx-fit

Experimental [Apache NuttX](https://nuttx.apache.org/) port for the Samsung Galaxy Fit3 (SM-R390, firmware base R390XXU0AZA3).

**Status: work in progress, not yet run on a watch.**

* Runs from PSRAM only; nothing is written to flash. A watchdog armed by the loader reboots back into the installed firmware.
* Output on the panel; no touch or keyboard yet.
* It calls display routines of the installed firmware. No Samsung firmware or code is included here.
* GitHub Actions builds it and puts `nuttx.bin` and the log on the `build-output` branch.

Risk: loading your own code on the watch can leave it unusable. Use at your own risk.

`chip/silk_font.h` is generated from DejaVu Sans Mono (Bitstream Vera licence). Made with the help of Claude, by Anthropic.
