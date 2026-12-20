# Blink v1 golden frames

`blink_v1.h` contains literal frames captured from three client encoders at
the commits linked below. The implicit C string terminators are not on the
wire. Payloads are test bytes, not executable bytecode.

| Client and immutable source | Capture |
| --- | --- |
| [CLI protocol builders](https://github.com/OpenBlink/openblink-cli/blob/248e090661b0872a99f1419e8bc1d1a09aa8adb3/src/ble/protocol.rs), [CRC](https://github.com/OpenBlink/openblink-cli/blob/248e090661b0872a99f1419e8bc1d1a09aa8adb3/src/ble/crc.rs) | Pass ASCII `123456789` to the Data and CRC functions, Program to slot 1, then call Reload and both Reset forms. |
| [VS Code protocol](https://github.com/OpenBlink/openblink-vscode-extension/blob/a0870a13308b100b3be88b622da57e4596bf3a6c/src/protocol.ts) | Capture `writeAsync` for `sendFirmware` to slot 2 and both `sendReset` forms. Input is ASCII `RITE0400` followed by bytes 0 through 7. A 20-byte characteristic write budget (ATT MTU 23 minus 3) produces two Data frames with payloads of 14 and 2 bytes. |
| [WebIDE protocol builders](https://github.com/OpenBlink/openblink-webide/blob/49314f6559982a9aeef0b41e422444f9c1715e3e/src/app/ble-protocol.js), [CRC](https://github.com/OpenBlink/openblink-webide/blob/49314f6559982a9aeef0b41e422444f9c1715e3e/src/app/lib/crc.js) | Use a larger write budget (244 bytes): a single Data frame contains ASCII `RITE0400`, NUL and ASCII `abcdefghijklmnopqrstuvw`. Compute the client CRC, Program to slot 1, and call Reload and Reset. |

The decoder takes characteristic value bytes, regardless of ATT write
mode. The [CLI](https://github.com/OpenBlink/openblink-cli/blob/248e090661b0872a99f1419e8bc1d1a09aa8adb3/src/ble/manager.rs)
prefers acknowledged writes, the extension prefers unacknowledged writes
when supported, and the [WebIDE transfer](https://github.com/OpenBlink/openblink-webide/blob/49314f6559982a9aeef0b41e422444f9c1715e3e/src/app/state/ble-transfer.js)
requests unacknowledged writes. No MTU negotiation, notifications, storage
or VM actions are part of the decoder.

## Legacy transport baseline

The current nRF app is not linked to this decoder. In the
[existing app](https://github.com/OpenBlink/openblink/blob/525ea82e8f277acc93388e2e412be51bc04921fe/src/drv/ble_blink.c)
and [nRF demo](https://github.com/OpenBlink/openblink-demo-nrf/blob/f33e769e8dbf31022ca470e44e46b4fb0162f176/src/drv/ble_blink.c),
Program notifications contain these strings without a terminating NUL:

~~~text
OK slot:1
OK slot:2
ERROR: Blink data size error
ERROR: Size exceeds buffer limits
ERROR: Blink program error
ERROR: CRC mismatch
ERROR: Blink version mismatch
ERROR: Blink size mismatch
ERROR: Blink unknown type
~~~

Console text is sent on the separate Console characteristic, also without
a terminating NUL (for example, `hi\n` is `68 69 0a`). The
[M5 demo](https://github.com/OpenBlink/openblink-demo-m5/blob/c4ff74ab2689e7907cfabb533c17bda8aac5a2da/src/drv/ble_blink.c)
has Console notifications but no Program notifications. These transport
observations are not decoder outputs.
