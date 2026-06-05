# Contributing

This is primarily a portfolio and learning project, but improvements are welcome.

Useful contribution areas include:

- SD card protocol robustness
- FAT32 parsing improvements
- host-side tests
- MSP430 GCC build support
- wiring diagrams and logic-analyzer captures
- documentation improvements

Please keep the MSP430G2553 RAM constraint in mind. Avoid changes that require a permanent 512-byte sector buffer unless the code path is optional or clearly documented for larger devices.
