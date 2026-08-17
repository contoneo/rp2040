# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

Raspberry Pi Pico (RP2040) bare-metal C++17 firmware. A potentiometer reading is sampled on the Pico
and transmitted over UART to a JDY-08 BLE module configured as **master**, which is paired with a
second JDY-08 configured as a transparent **slave** on the receiving end. The firmware also drives the
master module's pairing handshake (`AT+RST` / `AT+SCAN1` / `AT+CONNETn`) over the same UART.

There is no test suite, no linter, and no host-runnable build — everything targets the RP2040.

## Build / flash

Toolchain is the VS Code Raspberry Pi Pico extension layout under `~/.pico-sdk` (SDK 2.3.0,
toolchain 15_2_Rel1, picotool 2.3.0). `build/` is gitignored but already configured (Ninja, Release,
`PICO_PLATFORM=rp2040`).

```sh
# Incremental build (the extension's "Compile Project" task)
~/.pico-sdk/ninja/v1.13.2/ninja -C build

# Reconfigure from scratch (only if build/ is missing or CMakeLists.txt changed structurally)
PICO_SDK_PATH=~/.pico-sdk/sdk/2.3.0 PICO_TOOLCHAIN_PATH=~/.pico-sdk/toolchain/15_2_Rel1 \
  ~/.pico-sdk/cmake/v4.3.4/bin/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -S . -B build

# Load onto a board in BOOTSEL mode
~/.pico-sdk/picotool/2.3.0/picotool/picotool load build/pot_over_bluetooth.uf2 -fx
```

New `.cpp` files must be added to the `add_executable(...)` list in `CMakeLists.txt` — there is no
glob, and adding one needs the reconfigure command above, not just a rebuild.

### Seeed XIAO RP2040 build

`PICO_BOARD` is a normal CMake cache var (`CMakeLists.txt`), so the XIAO target lives in its own
build directory rather than replacing `build/`:

```sh
PICO_SDK_PATH=~/.pico-sdk/sdk/2.3.0 PICO_TOOLCHAIN_PATH=~/.pico-sdk/toolchain/15_2_Rel1 \
  ~/.pico-sdk/cmake/v4.3.4/bin/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DPICO_BOARD=seeed_xiao_rp2040 -S . -B build-xiao
~/.pico-sdk/ninja/v1.13.2/ninja -C build-xiao
```

Flashing is manual, not `picotool load`: hold the XIAO's BOOT button while plugging in USB-C so it
mounts as an `RPI-RP2` drive, then copy `build-xiao/pot_over_bluetooth.uf2` onto it. See the hardware
map below for why this board needs different UART pins and carries no debug output.

| Source | Role |
|--------|------|
| [pot_over_bluetooth.cpp](pot_over_bluetooth.cpp) | `main`: pin/MAC `#define`s, object construction, the 10 ms tick |
| [M_uart.cpp](M_uart.cpp) | UART RX ISR → line ring buffer; `write()` |
| [M_connection.cpp](M_connection.cpp) | handshake sequencing, STATE-pin ownership |
| [jdy08.cpp](jdy08.cpp) | JDY-08 wire format: command strings, reply predicates, `+DEV:` parsing |
| [M_potentiometer.cpp](M_potentiometer.cpp) | ADC0 sampling, 1–9 mapping |

`M_switch.cpp` and `M_callback_button.cpp` are on disk but **not** in the build — dead code kept for
reference. The debug buttons `M_callback_button` served were removed once the handshake became
self-recovering; see the state machine notes below.

## Hardware map

Pin assignments and the peer MAC are centralized as `#define`s at the top of
[pot_over_bluetooth.cpp](pot_over_bluetooth.cpp) (`UART_TX_PIN`, `UART_RX_PIN`, `BL_STATE_PIN`,
`POT_PIN`, `PEER_MAC`) and passed into `M_uart`/`M_connection`/`M_potentiometer` as constructor
params. `M_potentiometer` derives the ADC channel from its pin (`potPin - 26`), so `POT_PIN` must be
one of GP26–29 — it used to hardcode channel 0 and would silently sample GP26 whatever it was given.
Current wiring:

| GPIO | Role |
|------|------|
| 0/1 | stdio UART0 — where `printf` goes (`pico_enable_stdio_uart 1`, USB stdio **off**) |
| 2 | JDY-08 STATE/link pin, input, falling-edge IRQ — high means "linked" (`BL_STATE_PIN`) |
| 12–15 | Unused. Were debug buttons; nothing configures them now |
| 20 / 21 | UART1 TX / RX to the JDY-08 (`UART_TX_PIN` / `UART_RX_PIN`) |
| 26 | Potentiometer wiper → ADC0 |

`BAUD_RATE` in [M_uart.cpp](M_uart.cpp) is 115200 for the JDY-08; a commented 9600 alternative exists
for a JDY-23. The peer's MAC is passed as `PEER_MAC` from `main` into `M_connection`'s `mac_to_connect`
ctor param — `M_connection` stores the pointer as-is (no copy), so the argument must outlive the
object.

**Debug output and BLE traffic are on different UARTs** — `printf` lands on UART0 (GP0/GP1), the
module is on UART1. A USB serial console will show nothing.

### Seeed XIAO RP2040 wiring (`SEEED_XIAO_RP2040`)

The XIAO only breaks out 11 GPIOs on its castellated pads (D0–D10 = GPIO 26, 27, 28, 29, 6, 7, 0, 1,
2, 4, 3) — GP20/21 don't exist on this board. Worse, RP2040's UART-to-GPIO mux is fixed in silicon:
UART1 TX/RX only ever pair up on GPIO(4,5)/(8,9)/(20,21)/(24,25), and of those only the TX half (GP4)
is exposed on the XIAO. UART0's pair (GP0/1) is the *only* full-duplex hardware UART this board can
offer, so `pot_over_bluetooth.cpp`'s `#if defined(SEEED_XIAO_RP2040)` block moves the JDY-08 link onto
`uart0`/GP0(D6)/GP1(D7) instead of the Pico's `uart1`/GP20/GP21. `BL_STATE_PIN` (GP2/D8) and `POT_PIN`
(GP26/D0) are unchanged — both are exposed as-is.

Since UART0 is now claimed by the BLE link and the XIAO has no spare UART pins for a debug console,
this build carries **no debug output at all**: `pico_enable_stdio_uart`/`pico_enable_stdio_usb` are
both off in `CMakeLists.txt` for `PICO_BOARD=seeed_xiao_rp2040`, and the `printf` call sites in
`pot_over_bluetooth.cpp` and `M_uart::write()` are compiled out under the same macro. Bring-up on this
board means observing behavior directly (the paired slave's link state, the potentiometer value
arriving), not reading a trace.

`M_uart`'s constructor already took `uart_inst_t*` generically, but its ISR setup used to hardcode
`UART1_IRQ` — fixed to pick `UART0_IRQ`/`UART1_IRQ` from the `uart_inst_t*` it's given, so the class
now actually supports either peripheral as its own signature always implied.

## Architecture

### ISR trampoline / singleton pattern

The Pico SDK takes plain C function pointers for IRQ handlers, so `M_uart` and `M_connection` each
keep a `static ClassName* instance` set in their constructor plus a `static trampoline_callback()`
that forwards to a member function. **This means at most one instance of each class may exist** — a
second construction silently steals the singleton.

### Interrupts record, main context decides

**The core invariant: no ISR in this codebase parses, prints, allocates, or waits.** Both interrupt
handlers do the minimum and return; everything else happens in `M_connection::poll()`, called from
the main loop. Keep it that way — `printf` from an ISR can stall it for a full second (the SDK's
`print_mutex` is taken with a 1000 ms `PICO_STDIO_DEADLOCK_TIMEOUT_MS`, which main cannot release
while preempted), and the UART's 32-byte RX FIFO overruns after ~2.8 ms at 115200 (true of either
peripheral — see the XIAO wiring note above for why the JDY-08 link moves from `uart1` to `uart0`
on that board).

- **UART RX** (`M_uart::m_uart_read_queue`) drains the FIFO into a lock-free SPSC ring of completed
  lines (`lines[8][64]`, `head` written only by the ISR, `tail` only by main, `__dmb()` between
  payload and index) and returns. A run of more than `LINE_MAX - 1` bytes without a `\n` is flushed
  as its own chunk rather than truncated, so unterminated peer data (transparent mode) still gets
  through; a full queue drops the newest line and bumps `dropped_lines()`. `uart_set_irq_enables`
  also enables the RX-timeout interrupt, so a partial FIFO still fires — draining and returning
  never strands bytes.
- **GPIO bank 0** (`M_connection::gpio_callback`) only sets `state_fell` on a falling edge of the
  STATE pin. `M_connection` owns the RP2040's *shared* bank-0 callback via
  `gpio_set_irq_enabled_with_callback` and is the only user of it — `connection_pin` is the sole
  configured pin in the bank. Anything else added to bank 0 will be dispatched through this same
  callback, so it would need a branch here (or `gpio_add_raw_irq_handler` for independent
  ownership).

`M_uart` no longer calls back into `M_connection`, so the old `FunctionPointer` pointer-to-member and
the header include cycle are both gone.

### Protocol vocabulary vs. sequencing

[jdy08.hpp](jdy08.hpp) / [jdy08.cpp](jdy08.cpp) hold the module's **wire format** and nothing else:
the command strings (`jdy08::RESET`, `jdy08::SCAN`), the reply predicates (`is_ok`, `is_error`,
`is_scan_stop`), `parse_dev()` for `+DEV:` records, and `make_connect_cmd()`. Every function is pure
— no state, no I/O — so parsing can be reasoned about (or tested) without a state machine.

`M_connection` holds the **policy**: what to send next, how long to wait, when to give up. It calls
into `jdy08::` but owns no format knowledge. (`jdy08::is_error` is currently unused — the `+ERR`
reply seen in the traces is handled by letting the state time out and retry.)

This is a grammar/policy split, *not* a portable driver interface. The handshake *sequence* is still
JDY-08 shaped, and three of its quirks are baked into `M_connection` because they shape the order of
operations rather than the vocabulary: the `ResetWait` state (the module ACKs `AT+RST` then reboots),
the `Idle` link probe (a linked module drops to transparent mode and stops answering AT), and
`is_connected()` trusting "STATE steady high = linked". A different module would need a different
state machine, not just a different vocabulary file.

### Handshake state machine

`M_connection::poll()` drains the line queue, feeds each line to `on_line()`, and enforces timeouts.
State is a single `enum class State` with seven values: `Idle`, `ResetSent`, `ResetWait`, `ScanSent`,
`Scanning`, `ConnectSent`, `Connected`.

Dispatch is **event-major**: two switches on the same `state`, one per event source. `poll()`'s
switch handles time and pin events (deadline expiry, STATE edges); `on_line()`'s handles line
arrivals. The states partition almost disjointly between them — those waiting for a reply live in
`on_line`, those waiting for time or a pin live in `poll`. Both still use `default:`, so adding a
state compiles silently; the project sets no `-Wall`, so `-Wswitch` would not catch it either.

Flow: `AT+RST` → `+OK` → **wait for the module to reboot** (`ResetWait`) → `AT+SCAN1` → `+OK` → a
stream of `+DEV:n=MAC,rssi,name` lines → `jdy08::parse_dev` extracts index and MAC, and a match
against `mac_to_connect` records `peer_slot = n-1` → `+SCAN:STOP` builds and sends `AT+CONNET<slot>`
→ `+OK` reaches `Connected`. The comment block above `poll` records the real observed handshake
traces — keep it in sync when changing the state machine.

**`peer_slot` is scan-relative.** `AT+CONNETn` addresses a position in the *current* scan's results,
not a device, so the slot is meaningless once a new scan starts. It is reset to `-1` on entering
`Scanning` and in `start_connection()`; reusing a stale slot would connect to whatever now occupies
that position. This is why the command is built at send time rather than cached.

**`ResetWait` is not optional.** The module answers `AT+RST` with `+OK` and *then* reboots, silently
discarding anything sent during that window. Sending `AT+SCAN1` immediately on `+OK` gets no reply at
all, and the handshake loops `AT+RST` → `+OK` → `AT+SCAN1` → timeout forever. This was a real
regression; the original blink-driven code avoided it by accident, since it only sent the next
command on a STATE-pin edge, which always landed after the reboot.

**`Idle` is a link probe, not just a backoff.** A JDY-08 auto-reconnects to its last peer on
power-up, and once linked it is in transparent data mode and **stops interpreting AT commands
entirely** — `AT+RST` is forwarded to the peer as payload and never answered, so the handshake loops
`AT+RST` → timeout forever. `poll()` therefore dwells in `Idle` for `IDLE_DWELL_MS` before
handshaking: STATE steady high for the whole window means already linked (go straight to
`Connected`), while any falling edge (`edge_during_dwell`) proves the module is still searching.
A single `gpio_get()` is not enough — the pin blinks while unlinked, so a lone sample often catches
it high between pulses.

**Retries are timeout-driven; readiness is edge-driven.** Every send goes through `send_and_arm()`,
which arms `deadline`; on expiry the machine falls back to `Idle` via `start_connection()`. That's
the difference from the old design, where a module that stopped blinking stalled the handshake
forever. The STATE pin still matters in three places: it gates the `Idle` link probe above, a falling
edge advances `ResetWait` → `ScanSent` (with `RESET_SETTLE_MS` as a fallback so a silent module still
progresses), and a falling edge while `Connected` demotes to a fresh handshake.

`is_connected()` requires **both** `state == Connected` and the STATE pin high.

### Main loop

[pot_over_bluetooth.cpp](pot_over_bluetooth.cpp) constructs everything on the stack in `main`
(construction order matters: `M_uart` before `M_connection`), then ticks every `POLL_MS` (10 ms),
calling `conn.poll()` each time and doing potentiometer work on a separate `SAMPLE_MS` (50 ms)
cadence, re-armed with `delayed_by_ms(next_tick, ...)` so the leftover of the `POLL_MS` sleep does
not stretch every period. Sampling runs regardless of the link — only the `bt_serial.write()` is
gated on `is_connected()` — so the ADC can be observed while the handshake is down; `force_resend()`
on the rising edge of the link re-primes `set_pot` so the current level is retransmitted rather than
waiting for the next change. `M_potentiometer::get_pot_value` maps the ADC reading to 1–9 and returns `0` as a sentinel for "unchanged", so the payload on the wire
is a single ASCII digit `'1'`–`'9'`.

**The buckets do not span the converter's full 0..4095.** The outer `DEAD_ZONE` (500) counts at each
end saturate to levels 1 and 9, leaving `USABLE_SPAN` (3096) counts from 500 to 3595 divided into
`STEP` (344) buckets. A potentiometer rarely delivers the full range — end resistance, wiring and
mechanical travel all eat into it, by an amount that varies between pots and drifts over time — and
mapping the whole range makes 1 and 9 the first casualties. `HYST` makes that worse at exactly the
wrong end: reaching a bucket means pushing `HYST` counts *into* it, so the outermost buckets are the
hardest to enter. A real trace with a 475..3671 span reached neither 1 nor 9, for two different
reasons: `level_of(3671)` already returned 9 but the step up demanded 3753, while 475 sat above
bucket 1's ceiling so `candidate` never became 1 at all. The trade is ~24% of knob travel — 1 and 9
arrive slightly before the mechanical stops, which for a 9-position control is usually preferable.

`level_of()` clamps into the usable window before bucketing; `edge_below(l)` returns the first raw
count of level `l` and is the single source of truth for both hysteresis comparisons. A
`static_assert(STEP * LEVELS == USABLE_SPAN)` keeps the two agreeing — the previous full-range
mapping had `STEP * 9 == 4095 != 4096`, so the boundaries drifted apart towards the top.

Level changes are held off by **hysteresis**, not by a repeat counter: a new level is only accepted
once the reading is `HYST` (86, a quarter bucket) clear of the boundary it just crossed. Since a
bucket is 344 counts and observed ADC noise is ±10–25, a steady wiper can only flicker right at an
edge, and the deadband removes that without costing a sample of latency. Note that hysteresis
rejects *noise* (zero-mean, bounded) but not *drift*: a monotonic creep crosses any fixed threshold
eventually, which is what a failing wiper contact produces. Each call averages `OVERSAMPLE` (16)
conversions, ~32 µs — that is a 32 µs window, so it smooths noise but is useless against contact
glitches lasting milliseconds. Because only *changes* are transmitted, the sampling rate is not the send rate:
raising it costs CPU but adds no steady-state link traffic, and a fast sweep skips intermediate
levels rather than emitting each one. `set_pot == 0` doubles as "no sample yet" so the first reading is always
reported.

## Known rough edges

- **No heap at runtime.** Every buffer is a fixed member array; there are no `new`/`malloc` calls
  outside SDK init. Keep it that way — `pico_malloc` guards allocation with a plain
  `mutex_enter_blocking` (no timeout escape), so any allocation from an ISR risks a hard deadlock.
- Flags shared between ISR and main (`state_fell`, the ring's `head`/`tail`) are `volatile`, and
  each has exactly one writer per side, so no interrupt-disable is needed to read them. Anything new
  crossing that boundary needs the same discipline — a flag the ISR read-modify-writes (`|=`) must
  be cleared under `save_and_disable_interrupts()` instead.
- `M_connection` stores `mac_to_connect` as a bare pointer (no copy); the argument must outlive it.
