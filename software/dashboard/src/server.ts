import { WebSocketServer, WebSocket } from "ws";

import {
  decodePteryxPacket,
  describePteryxPacket,
  encodeCommand,
  PTERYX_STACK_MODULE_ID,
  PteryxCommand,
  PteryxPacketError,
} from "./pteryxPacket.js";

const wss = new WebSocketServer({ port: 8080 });

wss.on("connection", (ws: WebSocket) => {
  console.log("New client connected!");

  ws.on("message", (message: WebSocket.RawData) => {
    const buffer = Buffer.from(message as Uint8Array);

    try {
      console.log(describePteryxPacket(decodePteryxPacket(buffer)));
    } catch (error) {
      if (error instanceof PteryxPacketError) {
        // The firmware and the dashboard disagree about the packet format, so
        // dump the raw bytes to make the difference visible
        console.error(`Bad packet: ${error.message}`);
        console.error(`  raw: ${buffer.toString("hex")}`);
      } else {
        throw error;
      }
    }
  });

  ws.on("close", () => {
    console.log("Client disconnected.");
  });

  ws.send(encodeCommand(0, PTERYX_STACK_MODULE_ID, PteryxCommand.PING));
});

console.log("WebSocket server is running on ws://localhost:8080");
