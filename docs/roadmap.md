# Roadmap

Potential next improvements:

## Driver robustness

- Add more detailed SD error codes and UART diagnostics.
- Add retry policies for transient read failures.
- Add optional data-block CRC16 validation.
- Add card-detect and write-protect pin support.
- Add multi-block read support using CMD18/CMD12.

## Filesystem support

- Add FAT16 support.
- Add long filename support.
- Add subdirectory traversal.
- Add multiple partition scanning.
- Add file-open and file-read APIs instead of direct UART printing.
- Add optional full-sector buffering for larger MSP430 variants.

## Tooling and tests

- Add a host-side FAT image parser test for filesystem logic.
- Add a mocked SPI transaction test harness.
- Add a continuous-integration build check for MSP430 GCC, if a suitable toolchain image is available.
- Add logic-analyzer captures for SD initialization and CMD17 reads.

## Documentation

- Add photos of the hardware setup.
- Add UART demo output screenshots.
- Add a timing diagram for CMD17.
- Add a walkthrough of FAT32 boot-sector parsing.
