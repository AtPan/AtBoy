```text
  █████╗ ████████╗██████╗  ██████╗ ██╗   ██╗
 ██╔══██╗╚══██╔══╝██╔══██╗██╔═══██╗╚██╗ ██╔╝
 ███████║   ██║   ██████╔╝██║   ██║ ╚████╔╝
 ██╔══██║   ██║   ██╔══██╗██║   ██║  ╚██╔╝
 ██║  ██║   ██║   ██████╔╝╚██████╔╝   ██║
 ╚═╝  ╚═╝   ╚═╝   ╚═════╝  ╚═════╝    ╚═╝

                 GAME BOY DMG EMULATOR
                      By: AtPan



  ╔══════════════════════════════════════════════════╗
  ║                ATBOY Verification                ║
  ║                    TEST SUITE                    ║
  ╠════════════════════════════════════════╦═════════╣
  ║ SingleStepTests/SM83 CPU               ║  87.63% ║
  ╠════════════════════════════════════════╬═════════╣
  ║ Blargg's CGB Sound Roms                ║  00.00% ║
  ╟────────────────────────────────────────╫─────────╢
  ║ Blargg's CPU Roms                      ║  00.00% ║
  ╟────────────────────────────────────────╫─────────╢
  ║ Blargg's DMG Roms                      ║  00.00% ║
  ╟────────────────────────────────────────╫─────────╢
  ║ Blargg's Instruction Timing Roms       ║  00.00% ║
  ╟────────────────────────────────────────╫─────────╢
  ║ Blargg's Interrupt Timing Roms         ║  00.00% ║
  ╟────────────────────────────────────────╫─────────╢
  ║ Blargg's Memory Timing Roms            ║  00.00% ║
  ╟────────────────────────────────────────╫─────────╢
  ║ Blargg's Memory Timing 2 Roms          ║  00.00% ║
  ╟────────────────────────────────────────╫─────────╢
  ║ Blargg's OAM Bug Roms                  ║  00.00% ║
  ╟────────────────────────────────────────╫─────────╢
  ║ Blargg's Halt Bug Rom                  ║  00.00% ║
  ╠════════════════════════════════════════╬═════════╣
  ║ Little Things GB Double Halt Rom       ║  00.00% ║
  ╚════════════════════════════════════════╩═════════╝
```

---

# Usage

## How to Use
### Build emulator
make

### Run emulator
make run

### Build CPU test executable
make bin/cpu_test

### Build and run CPU tests
make test-cpu

### Debug emulator
make debug

### Clean everything
make clean
