# pot_over_bluetooth

Bare-metal C++17 firmware for the Raspberry Pi Pico (RP2040) that reads a
potentiometer and sends its level wirelessly over a pair of JDY-08 BLE modules.

A potentiometer is sampled on the Pico, quantized to a level from 1 to 9, and
sent over UART to a JDY-08 configured as **master**. The master pairs with a
second JDY-08 configured as a transparent **slave** on the receiving end, so
whatever digit the Pico sends arrives at the other side unchanged. The firmware
also drives the master's pairing handshake (`AT+RST`, `AT+SCAN1`,
`AT+CONNETn`) over the same UART, and recovers on its own when the link drops.

The project has no dependencies beyond the Raspberry Pi Pico SDK and no host
build. Everything targets the RP2040.

## Hardware

### Raspberry Pi Pico

| GPIO | Role |
|------|------|
| 0 / 1 | Stdio UART0 (`printf` debug output, 115200 baud) |
| 2 | JDY-08 STATE pin (input, falling-edge interrupt). High means linked. |
| 12–15 | Unused |
| 20 / 21 | UART1 TX / RX to the JDY-08 |
| 26 | Potentiometer wiper, ADC0 |

Debug output and BLE traffic use different UARTs. `printf` goes to GP0/GP1, the
JDY-08 is on GP20/GP21, so a USB serial console will show nothing. Attach a
USB-serial adapter to GP0/GP1 to see the trace.

### Seeed XIAO RP2040

The XIAO exposes only 11 GPIOs (D0–D10 = GP26, 27, 28, 29, 6, 7, 0, 1, 2, 4, 3),
and GP20/GP21 are not among them. The only full-duplex hardware UART pair it
can offer is UART0 on GP0/GP1 (D6/D7), so the JDY-08 link moves to `uart0` on
that board.

Because UART0 is now used by the BLE link, this build has **no debug output**.
Bring-up means watching the behaviour directly: the paired slave's link state
and the level arriving on the receiving end.

| GPIO (XIAO pad) | Role |
|-----------------|------|
| 0 (D6) | UART0 TX to the JDY-08 |
| 1 (D7) | UART0 RX from the JDY-08 |
| 2 (D8) | JDY-08 STATE pin |
| 26 (D0) | Potentiometer wiper, ADC0 |

Pin assignments are `#define`s at the top of
[pot_over_bluetooth.cpp](pot_over_bluetooth.cpp). The `POT_PIN` must be one of
GP26–GP29, because the ADC channel is derived from it.

### JDY-08 modules

- The master (on the Pico) is configured to run `AT` commands.
- The slave (on the receiver) is configured as a transparent slave.
- The Pico's peer MAC address is set by `PEER_MAC` in
  [pot_over_bluetooth.cpp](pot_over_bluetooth.cpp).

The UART baud rate is 115200 for the JDY-08. A commented-out 9600 setting is
kept in [M_uart.cpp](M_uart.cpp) for the JDY-23.

## Building

The project uses the Raspberry Pi Pico VS Code extension layout under
`~/.pico-sdk` (SDK 2.3.0, toolchain 15_2_Rel1, picotool 2.3.0). Adjust the
paths if your install differs.

### Pico

```sh
# Configure once (or after changing CMakeLists.txt structurally)
PICO_SDK_PATH=~/.pico-sdk/sdk/2.3.0 PICO_TOOLCHAIN_PATH=~/.pico-sdk/toolchain/15_2_Rel1 \
  ~/.pico-sdk/cmake/v4.3.4/bin/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -S . -B build

# Compile
~/.pico-sdk/ninja/v1.13.2/ninja -C build
```

Load the firmware with the board in BOOTSEL mode:

```sh
~/.pico-sdk/picotool/2.3.0/picotool/picotool load build/pot_over_bluetooth.uf2 -fx
```

### Seeed XIAO RP2040

The XIAO target has its own build directory, so it does not replace `build/`:

```sh
PICO_SDK_PATH=~/.pico-sdk/sdk/2.3.0 PICO_TOOLCHAIN_PATH=~/.pico-sdk/toolchain/15_2_Rel1 \
  ~/.pico-sdk/cmake/v4.3.4/bin/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DPICO_BOARD=seeed_xiao_rp2040 -S . -B build-xiao
~/.pico-sdk/ninja/v1.13.2/ninja -C build-xiao
```

Flash it manually: hold the XIAO's BOOT button while plugging in USB-C so it
mounts as an `RPI-RP2` drive, then copy `build-xiao/pot_over_bluetooth.uf2`
onto that drive.

New `.cpp` files must be added to the `add_executable(...)` list in
`CMakeLists.txt`. There is no glob, so adding a file needs a reconfigure, not
just a rebuild.

## How it works

### Source layout

| File | Role |
|------|------|
| [pot_over_bluetooth.cpp](pot_over_bluetooth.cpp) | `main`: pin and MAC definitions, object construction, the 10 ms tick |
| [M_uart.cpp](M_uart.cpp) | UART RX interrupt into a line queue; `write()` |
| [M_connection.cpp](M_connection.cpp) | Handshake sequencing and STATE-pin handling |
| [jdy08.cpp](jdy08.cpp) | JDY-08 wire format: command strings, reply matching, `+DEV:` parsing |
| [M_potentiometer.cpp](M_potentiometer.cpp) | ADC sampling, oversampling, mapping to levels 1–9, hysteresis |

`M_switch.cpp` and `M_callback_button.cpp` are kept for reference only. They
are not part of the build.

### Main loop

`main` runs a 10 ms loop (`POLL_MS`):

1. `conn.poll()` drains received lines and drives the handshake.
2. When the link comes up, the potentiometer is forced to resend its current
   level.
3. Every 50 ms (`SAMPLE_MS`), the potentiometer is sampled. The level is sent
   only if it changed and the link is up.

Sampling runs regardless of the link, so the ADC can be observed while the
handshake is still in progress.

### Interrupts record, main context decides

No interrupt handler parses, prints, allocates, or waits:

- **UART RX** drains the hardware FIFO into a lock-free ring of completed lines
  (8 lines of up to 63 characters). A full ring drops the newest line and
  increments a counter.
- **GPIO** (the STATE pin) only sets a flag on a falling edge.

Everything else happens in `M_connection::poll()`, called from the main loop.

### Pairing handshake

`M_connection` is a state machine with these states: `Idle`, `ResetSent`,
`ResetWait`, `ScanSent`, `Scanning`, `ConnectSent`, and `Connected`.

The normal sequence is:

```
AT+RST      -> +OK          module acknowledges, then reboots
            (ResetWait)     wait for a STATE pulse, or a fallback timer
AT+SCAN1    -> +OK
            +DEV:n=MAC,rssi,name  ... one line per device found
            +SCAN:STOP
AT+CONNETn  -> +OK          n is the peer's slot in that scan
            (Connected)
```

Notes on the handshake:

- **Idle is a link probe.** A JDY-08 reconnects to its last peer on power-up.
  Once linked, it enters transparent mode and stops answering AT commands. The
  firmware waits 1.5 s in `Idle` first. If the STATE pin stays high for that
  whole window, the link is already up and the firmware goes straight to
  `Connected`. If it pulses, the module is still searching, and the handshake
  starts.
- **`ResetWait` is required.** The module drops any command sent while it
  reboots, so `AT+SCAN1` is sent only after the module signals that it is
  ready again.
- **Every step has a timeout.** On expiry the state machine returns to `Idle`
  and starts over, so a stalled module recovers without a reset.
- **A lost link restarts the handshake.** A falling STATE edge while
  `Connected` returns the state machine to `Idle`.
- **Slots are scan-relative.** `AT+CONNETn` takes a position in the current scan
  results, not a device address. The slot is recorded during each scan and
  reset when a new scan starts.

### Potentiometer mapping

The ADC reading (0–4095) is averaged over 16 conversions and mapped to a level
from 1 to 9.

- The outer 500 counts at each end saturate to levels 1 and 9. A
  potentiometer rarely covers its full range, so this lets the ends be reached
  before the mechanical stops.
- The remaining 3096 counts are split into nine buckets of 344 counts each.
- Hysteresis of 86 counts (a quarter bucket) is required before a level change
  is accepted. This keeps a steady wiper from flickering between two levels
  near a boundary.

Only changes are transmitted, so the sample rate does not change the amount of
traffic on the link. The payload is a single ASCII digit, `'1'` to `'9'`.

## Known limitations

- **No heap at runtime.** All buffers are fixed-size members. Allocating from an
  interrupt risks a deadlock, so this must stay the case.
- **Debug output is off on the XIAO** (see above).
- **The peer MAC is hard-coded.** Change `PEER_MAC` in
  [pot_over_bluetooth.cpp](pot_over_bluetooth.cpp) to pair with a different
  slave.
- **Hysteresis rejects noise, not drift.** A wiper that slowly creeps across a
  boundary will eventually change level. A 32 µs oversampling window does not
  filter out contact glitches lasting milliseconds.
- **No tests or linter.** The code targets the RP2040 only and cannot be built
  or run on a host machine.

## Project notes

[CLAUDE.md](CLAUDE.md) has design notes on the interrupt model, the handshake
timing, and the potentiometer mapping, and is the best place to start before
changing the state machine.
