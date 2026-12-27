# Control Computer API

How to monitor and control Pteryx stacks over CAN FD. Every stack broadcasts everything it sends, so the control computer sees all data on the bus.

All multi-byte numbers are little-endian.

## Bus settings

| Setting | Value |
|---|---|
| Type | ISO CAN FD, bit rate switching on |
| Bit rate | 1 Mbit/s arbitration (70% sample point), 2 Mbit/s data (67% sample point) |
| IDs | Standard, 11 bit |

## 1. Packets

| Bytes | Field | |
|---|---|---|
| 1 | type | 0 = sensor, 1 = actuator, 2 = command |
| 1 | stack ID | Sensor data and replies: the stack that sent it. Everything else: the stack it is for |
| 1 | module ID | 1-254 = a module, 255 = the stack itself |
| 2 | payload size | |
| n | payload | See section 3 |
| 2 | CRC | CRC-16/CCITT-FALSE of everything before it (`"123456789"` gives `0x29B1`) |

## 2. Sending packets as CAN frames

Split the packet into pieces of up to 63 bytes. Send each piece as one frame, in order:

| Byte | Contents |
|---|---|
| 0 | First frame: `0x80`. After that: 1, 2, 3 ... 127, 0, 1 ... |
| 1-63 | The next piece of the packet |

**CAN ID** = base + sender ID. The control computer is sender 255. Stacks use their stack ID.

| Packet type | Base | Control computer sends | Stack 5 sends |
|---|---|---|---|
| Actuator | `0x000` | `0x0FF` | `0x005` |
| Command | `0x100` | `0x1FF` | `0x105` |
| Sensor | `0x200` | - | `0x205` |

To receive, keep one buffer per CAN ID:
1. Byte 0 is `0x80`: clear the buffer and start a new packet.
2. Byte 0 is not the number you expected: a frame was lost. Ignore frames until the next `0x80`.
3. Stop once you have payload size + 7 bytes. Anything after that is padding.
4. Check the CRC.

Finish sending one packet before starting another with the same CAN ID.

**Example:** ping stack 0. The packet is `02 00 FF 01 00 00 C3 F9`, sent as one frame with ID `0x1FF`:

    80 02 00 FF 01 00 00 C3 F9 00 00 00

The last three bytes are padding, because CAN FD has no 9 byte frame.

## 3. Payloads

### Sensor (stack to control computer)

Sent by each module at its configured update rate. The format depends on the module type:

| Module type | Payload |
|---|---|
| `LIMIT_SWITCH` | 1 byte. Bit 0 = channel 0 ... bit 3 = channel 3 |

### Actuator (control computer to stack)

The payload goes straight to the module, so the format depends on the module type. No actuator modules exist yet. Add their formats here.

Actuator packets are not acknowledged. Check the module's sensor data to confirm that it changed state.

### Command (both directions)

Send commands to module ID 255. The first payload byte is the command, and the rest is its data.

| Command | Data | Reply |
|---|---|---|
| 0 `PING` | - | `PONG` |
| 2 `SET_CONFIG` | Configuration JSON, up to 32 KB | `ACK` or `NACK` |
| 3 `GET_CONFIG` | - | `CONFIG`, or `NACK` if there is none |

| Reply | Data |
|---|---|
| 1 `PONG` | - |
| 4 `CONFIG` | Configuration JSON |
| 5 `ACK` | 1 byte: the command that succeeded |
| 6 `NACK` | 1 byte: the command that failed |

Unknown commands and corrupted packets get no reply, so use a timeout. Allow 5 seconds for `SET_CONFIG`. The stack does nothing else while it saves, so never send it during a test.

## 4. Configuration

```json
{
  "stack_id": 5,
  "modules": [
    {
      "id": 1,
      "type": "LIMIT_SWITCH",
      "update_rate_hz": 10,
      "channels": [{ "inverted": false }, { "inverted": true }]
    }
  ]
}
```

- `stack_id`: 0-254, different for every stack on the bus
- `id`: 1-254, different for every module in the stack
- `update_rate_hz`: 1-1000, 10 if left out
- `channels`: optional, not inverted if left out

A new configuration takes effect the next time the stack is powered on. A stack without a valid configuration runs as stack 0 with no modules, so connect new stacks one at a time to configure them.
