/**
 * Encoder and decoder for the Pteryx packet format used by the stack firmware.
 *
 * This mirrors stack-firmware/src/networking/network_controller/packet_builder.
 * If the format changes there, it has to change here too.
 *
 * | packetType | stackId | moduleId | payloadSize | payload | CRC |
 * | 1 byte     | 1 byte  | 1 byte   | 2 bytes     | n bytes | 2   |
 *
 * Every multi-byte field is little-endian, and the CRC covers the header and
 * the payload together.
 */

export const PTERYX_PACKET_HEADER_SIZE = 5;
export const PTERYX_PACKET_CRC_SIZE = 2;
export const MAX_PTERYX_PACKET_SIZE = 65535;

/** Must match PteryxPacketType in packet.h. */
export enum PteryxPacketType {
  SENSOR = 0,
  ACTUATOR = 1,
  COMMAND = 2,
}

/** Must match PteryxCommand in packet.h. */
export enum PteryxCommand {
  PING = 0,
  PONG = 1,
  SET_CONFIG = 2,
  GET_CONFIG = 3,
  CONFIG = 4,
  ACK = 5,
  NACK = 6,
}

/** moduleId meaning "for the stack itself, not for any one module". */
export const PTERYX_STACK_MODULE_ID = 0xff;

export interface PteryxPacket {
  packetType: PteryxPacketType;
  stackId: number;
  moduleId: number;
  payload: Buffer;
}

/** CRC-16/CCITT-FALSE, the checksum the firmware appends to every packet. */
export function crc16CcittFalse(data: Uint8Array): number {
  let crc = 0xffff;

  for (const byte of data) {
    crc ^= byte << 8;

    for (let bit = 0; bit < 8; bit++) {
      crc = crc & 0x8000 ? ((crc << 1) ^ 0x1021) & 0xffff : (crc << 1) & 0xffff;
    }
  }

  return crc;
}

export class PteryxPacketError extends Error {}

export function encodePteryxPacket(packet: PteryxPacket): Buffer {
  const crcOffset = PTERYX_PACKET_HEADER_SIZE + packet.payload.length;
  const size = crcOffset + PTERYX_PACKET_CRC_SIZE;

  if (size > MAX_PTERYX_PACKET_SIZE) {
    throw new PteryxPacketError(`Packet would be ${size} bytes, too large to send`);
  }

  const buffer = Buffer.alloc(size);
  buffer.writeUInt8(packet.packetType, 0);
  buffer.writeUInt8(packet.stackId, 1);
  buffer.writeUInt8(packet.moduleId, 2);
  buffer.writeUInt16LE(packet.payload.length, 3);
  packet.payload.copy(buffer, PTERYX_PACKET_HEADER_SIZE);
  buffer.writeUInt16LE(crc16CcittFalse(buffer.subarray(0, crcOffset)), crcOffset);

  return buffer;
}

export function encodeCommand(
  stackId: number,
  moduleId: number,
  command: PteryxCommand,
  data: Buffer = Buffer.alloc(0)
): Buffer {
  return encodePteryxPacket({
    packetType: PteryxPacketType.COMMAND,
    stackId,
    moduleId,
    payload: Buffer.concat([Buffer.from([command]), data]),
  });
}

/**
 * Decodes one Pteryx packet.
 *
 * @throws PteryxPacketError if the buffer is truncated, its length disagrees
 * with the payload size in its header, or its CRC does not match. Packets
 * arrive over a websocket, so a failure here means the firmware and the
 * dashboard disagree about the format rather than that a byte got corrupted.
 */
export function decodePteryxPacket(buffer: Buffer): PteryxPacket {
  if (buffer.length < PTERYX_PACKET_HEADER_SIZE + PTERYX_PACKET_CRC_SIZE) {
    throw new PteryxPacketError(
      `Packet is ${buffer.length} bytes, too short to hold a header and a CRC`
    );
  }

  const payloadSize = buffer.readUInt16LE(3);
  const expectedLength =
    PTERYX_PACKET_HEADER_SIZE + payloadSize + PTERYX_PACKET_CRC_SIZE;

  if (buffer.length !== expectedLength) {
    throw new PteryxPacketError(
      `Header declares a ${payloadSize} byte payload, so the packet should be ` +
        `${expectedLength} bytes, but it is ${buffer.length}`
    );
  }

  const checksummedSize = PTERYX_PACKET_HEADER_SIZE + payloadSize;
  const sentCrc = buffer.readUInt16LE(checksummedSize);
  const computedCrc = crc16CcittFalse(buffer.subarray(0, checksummedSize));

  if (sentCrc !== computedCrc) {
    throw new PteryxPacketError(
      `CRC mismatch: packet carries 0x${sentCrc.toString(16)}, ` +
        `computed 0x${computedCrc.toString(16)}`
    );
  }

  return {
    packetType: buffer.readUInt8(0),
    stackId: buffer.readUInt8(1),
    moduleId: buffer.readUInt8(2),
    payload: buffer.subarray(PTERYX_PACKET_HEADER_SIZE, checksummedSize),
  };
}

/** A one line description of a packet, for logging. */
export function describePteryxPacket(packet: PteryxPacket): string {
  const type = PteryxPacketType[packet.packetType] ?? `UNKNOWN(${packet.packetType})`;
  const target =
    packet.moduleId === PTERYX_STACK_MODULE_ID
      ? "stack"
      : `module ${packet.moduleId}`;

  return `${type} from stack ${packet.stackId} for ${target}: ${packet.payload.length} bytes [${packet.payload.toString("hex")}]`;
}
