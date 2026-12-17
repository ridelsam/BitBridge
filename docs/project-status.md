# Project status

## Current milestone

Independent Ethernet bring-up: host discovery is complete. Bare-metal lwIP with
DHCP and ping as the first IP verification gate is agreed. The prerequisite
64 MHz HSI/PLL clock change builds; the user reports existing behavior remains
working, and GDB reports `SystemCoreClock = 64000000` after clock initialization.
The matching Ethernet HAL files are imported, enabled and compiled. The
initialization helper, LAN8742A configuration and Ethernet MSP clocks/pins are
implemented. On target, HAL initialization returns `HAL_OK` and reports a
100 Mbps full-duplex link. PHY ID readback matches LAN8742A revision 1.
Four aligned RX/TX descriptor and frame-buffer arrays are connected through
checked HAL list initializers. Build, linked placement and the inspected RX/TX
descriptor links/initial ownership pass. A checked MAC/DMA start and an RX
polling/recycling helper are implemented and integrated in the foreground loop.
Broadcast ARP reception, descriptor release and RX chain wraparound/reuse are
exercised on hardware. Bare-metal lwIP initialization returns on the board.
Ethernet interface registration is verified. Selecting the default interface is next.
The build/debug/LED baseline and initial low-rate UART tests are complete.

## Verified state

- User-supplied Windows output identifies the Realtek USB GbE dongle as Ethernet,
  interface index 30, Up at 100 Mbps, with address `192.168.137.1/24` and an
  on-link route for `192.168.137.0/24`. Link LEDs are reported lit at both ends.
  Wi-Fi has the default route through `10.0.0.1`; the user confirms Wi-Fi Internet
  Connection Sharing targets Ethernet. No board DHCP exchange is verified.
- NUCLEO-F767ZI, board `MB1137-F767ZI-B01`, onboard ST-LINK attached to WSL.
- Make builds the Cortex-M7/hard-float firmware with Arm GNU 14.2.Rel1 and
  STM32CubeF7 v1.16.2. Startup was generated with CubeIDE 1.9.0/CubeMX 6.5.0;
  source configuration is now maintained manually. The `.ioc` was removed.
- OpenOCD programs and verifies the ELF over 1 MHz SWD. GDB reaches `main()`;
  initialization reaches the main loop. LD1 remains lit after B2 reset.
- Baseline commit: `a2e2100` (`STM32F767 build and debug baseline`).
- SB4/SB5/SB6/SB7 are visually fitted. ST-LINK VCP opens in WSL as
  `/dev/ttyACM0` using pySerial miniterm at 115200, 8N1, no flow control or local echo.
- USART3 uses PD8/PD9, AF7 push-pull, pull-ups, low GPIO speed. The project
  `HAL_UART_MspInit()` enables USART3/GPIOD clocks; its strong definition is linked.
- The file-private `huart3` handle and manual initializer select TX/RX at 115200,
  8N1, oversampling 16, majority-vote sampling, and no hardware flow control.
  Initialization failure enters `Error_Handler()`.
- A one-shot blocking transmit of a string initialized to `U\r\n` is implemented
  with a 100 ms timeout and checked status. LD1 lights only after success.
  Hardware observation confirms `U` and a new line on startup and B2 reset.
- Generator markers and empty sections were removed from `Core`; vendor notices
  remain. The comment cleanup produced an identical programming image.
- The one-byte polling receive/echo loop is exercised with terminal local echo
  disabled. Typed characters appear in the terminal, including the follow-up
  interactive check after the timeout discussion. The loop retries receive
  timeout, echoes successful reception, and checks transmit status.
- Ethernet HAL source/header match the CubeF7 v1.16.2 originals byte for byte.
  `HAL_ETH_MODULE_ENABLED` is enabled and the source is in the Make inputs;
  its object exists and the build passes.
- lwIP 2.1.2 builds with 19 selected sources, `NO_SYS=1`, four-byte allocator
  alignment and IPv4/ARP/UDP/DHCP/ICMP support. `sys_now()` reads `HAL_GetTick()`.
  With the dongle connected, GDB showed `HAL_ETH_Init()` returning `HAL_OK`
  and `lwip_init()` returning to the startup UART call in `main()`.
- Source review confirms a private Ethernet handle and six-byte MAC array
  (`02:00:00:00:00:01`), an `MX_ETH_Init()` configuration helper using
  auto-negotiation, RMII, polling and software checksums, and LAN8742A management
  address/status definitions matching the vendor board example. These changes
  are now exercised through HAL initialization on hardware.
- `HAL_ETH_MspInit()` enables GPIO A/B/C/G and Ethernet clocks, then configures
  PA1/PA2/PA7, PB13, PC1/PC4/PC5 and PG11/PG13 as AF11, push-pull, no-pull,
  very-high-speed. Source review and Make build pass; successful HAL initialization
  exercises the hook on target. The user confirms JP6/JP7 are fitted.
- `main()` now calls `MX_ETH_Init()` after UART initialization. The helper checks
  `HAL_ETH_Init(&heth)` and enters `Error_Handler()` on non-success. Build passes;
  the linked ELF contains the project MSP hook as a strong symbol. User-supplied
  GDB output records `HAL_OK`, `HAL_ETH_STATE_READY`, speed `0x4000` (100 Mbps)
  and duplex `0x800` (full duplex). This establishes the exercised initialization
  and negotiation path, not frame transfer or IP connectivity. The vendor source reports an
  unused handle parameter in `ETH_MACAddressConfig()`.
- Checked PHY identifier reads after initialization store registers 2/3 into
  private `uint32_t` variables `phy_id1`/`phy_id2`. Source review and build pass.
  User-supplied GDB output gives `0x0007` and `0xC131`, matching the LAN8742A
  manufacturer/model identifier and silicon revision 1 in the
  [PHY datasheet](https://www.microchip.com/content/dam/mchp/documents/OTH/ProductDocuments/DataSheets/DS_LAN8742_00001989A.pdf).

## Limitations and open items

- `MX_ETH_Init()` now contains checked `HAL_ETH_Start()`. `Ethernet_Poll()` polls
  for a complete frame, provides a pre-release GDB inspection point, returns
  exactly `SegCount` descriptors from `FSRxDesc`, orders ownership handoff with
  DMB, clears the segment count and clears/resumes RBUS through DMASR/DMARPDR.
  The helper is called before the blocking UART receive; a DMB precedes MAC/DMA
  start. Source review and build pass. User-supplied GDB output at the pre-release
  inspection point establishes one received frame: one segment, length 60 excluding
  CRC, first/last descriptor `0x20003058`, buffer `0x20001808`, status `0x00400320`
  (CPU-owned, first/last set, error-summary clear). The first 42 captured bytes
  decode as an Ethernet broadcast ARP request/probe: source MAC
  `5C:85:7E:32:BF:98`, EtherType `0x0806`, sender IPv4 `0.0.0.0`, target IPv4
  `192.168.137.1`. This is not the requested target `192.168.137.2`; likely host
  address-conflict probing. After `finish`, GDB shows `SegCount = 0` and descriptor
  status `0x80400320`, confirming release to DMA. Subsequent frame metadata walks
  descriptors 1, 2, 3 and back to 0, demonstrating continued reception and buffer
  reuse. On the reused descriptor 0, captured ARP bytes show sender IPv4
  `192.168.137.1`, target IPv4 `192.168.137.2`, matching the host's ping-triggered
  address-resolution request. Explicit RBUS exhaustion/recovery, sustained-rate
  behavior and loss/error characterization remain unverified.
- Checked RX/TX descriptor-list initialization calls are implemented after PHY
  identification and build successfully. ELF inspection places all four arrays
  in `.bss` within DMA-accessible DTCM (`0x20000000`–`0x2001FFFF`), with four-byte
  alignment and no overlap: RX descriptors `0x20003058`/128 bytes, TX descriptors
  `0x20002FD8`/128 bytes, RX buffers `0x20001808`/6096 bytes, TX buffers
  `0x20000038`/6096 bytes. User-supplied GDB output confirms both handle pointers
  select descriptor 0. RX descriptor 0 has status `0x80000000`, control/size
  `0x45F4`, buffer `0x20001808`, and next descriptor `0x20003078`. Subsequent
  complete output confirms RX descriptor 3 points to buffer `0x200029E4` and wraps
  to descriptor 0 at `0x20003058`. TX descriptors 0/3 have status `0x00100000`
  (chained, CPU-owned), zero buffer lengths, buffers `0x20000038`/`0x20001214`,
  and next links `0x20002FF8`/`0x20002FD8`; the last wraps to TX descriptor 0.
  Enhanced fields shown are zero. These initial-state checks preceded MAC/DMA start.
- Source inspection finds no CPU cache-enable calls. User-supplied GDB output
  reading `SCB->CCR` bit 16 reports zero: data cache is disabled in the exercised
  firmware. Reassess buffer visibility requirements before enabling it.
- VS Code IntelliSense configuration now mirrors the Makefile's Arm compiler,
  target flags, defines and include paths. Compiler syntax checks using that
  configuration pass for main, MSP and Ethernet HAL sources. Declaration and
  definition navigation for `pbuf_alloc()` was exercised in VS Code.
- The transmit count is corrected to `sizeof(data) - 1U`, selecting three bytes
  without the string initializer's trailing NUL. No raw-byte capture is recorded.
- No raw-byte capture, burst/overrun test, or clock-frequency measurement has been
  performed. Previously exercised SYSCLK/HCLK/PCLK1/PCLK2 settings were nominally
  16/16/8/16 MHz. The new HSI/PLL configuration (M=16, N=128, P=2, Q=4, R=2)
  selects nominal 64/64/32/64 MHz with voltage scale 3 and two Flash wait states.
  Source review and Make build pass. The user reports existing behavior remains
  working after the requested programming/startup/UART checks. GDB stopped at
  `MX_GPIO_Init()` and printed `SystemCoreClock = 64000000`. This confirms the
  software-calculated HCLK, not a measured frequency. Existing linker warnings remain.
- Linker warnings remain for no-OS `_close`, `_lseek`, `_read`, and `_write` stubs
  and an RWE Flash load segment. Standard-I/O retargeting is not implemented;
  ELF permission flags do not establish hardware memory permissions.
- `ethernetif_init()` sets the MAC address, MTU, flags and output callbacks.
  `low_level_output()` checks ownership and length, copies a pbuf chain into
  one TX buffer and submits it via HAL. GDB confirmed that `netif_add()` called
  `ethernetif_init()`, which returned `ERR_OK`. The input and output callbacks
  were populated and both the registration result and `netif_list` matched `&gnetif`.
  TX on the wire, DHCP and ping remain unverified.
- Ethernet requires a higher HCLK than the previously exercised 16 MHz configuration; see
  [RM0410](https://www.st.com/resource/en/reference_manual/rm0410-stm32f7-series.pdf).

## Exact next action

Call `netif_set_default(&gnetif)` after successful registration and verify
`netif_default` in GDB. Then copy received frames into pbufs before DMA
reuse, deliver them to lwIP, service timeouts, configure link and administrative
state, start DHCP and verify ping from Windows.
Keep the 100 ms UART wait's service-latency limitation explicit; the raw RX
diagnostic does not establish throughput or burst handling.
Data cache is disabled; no cache maintenance is added. DTCM placement results
from the current `.bss` layout; no dedicated placement section is enforced.
The board PHY supplies the 50 MHz RMII reference; the vendor RTOS example's IRQ
and MCO setup should not be imported into this polling design.
Continue toward bidirectional frame transfer, a DHCP lease, then Windows ping replies.

## Later decisions

Transport, static-address configuration, buffering, overload/reconnect policy, and
host tool design remain open. See the [roadmap](../README.md#roadmap) and
[development procedures](development.md).
