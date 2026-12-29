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
  ║ Blargg's CPU Roms                      ║  00.00% ║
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
