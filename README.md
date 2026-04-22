# Sprout

Houseplant stack: **ESP32** (sensors + pump + NeoPixel) exposes a **LAN HTTP API**; a **Node MCP bridge** talks to it over Wi‑Fi so **Claude Desktop** can use tools like `sprout_get_state`. Optional **device → server** HTTPS push and **Notion** journaling live on the bridge machine.


## How it works (diagram)

```mermaid
flowchart LR
  U[Claude Desktop] -->|MCP over stdio| B[Sprout Bridge<br/>Node.js]
  B -->|HTTP + Bearer token| D[ESP32 Device API<br/>/api/v1/*]
  D --> S[Sensors<br/>soil + BH1750 + DHT22]
  D --> A[Actuators<br/>pump/relay + NeoPixel]
  D -. optional periodic POST .-> O[Outbound Server]
  B -. optional journal write .-> N[Notion API]
```

### Request flow

```mermaid
sequenceDiagram
  participant C as Claude Desktop
  participant M as MCP Bridge
  participant E as ESP32 API
  participant P as Pump Governor

  C->>M: sprout_get_state / sprout_water / ...
  M->>E: HTTP request + Authorization Bearer token
  E->>P: apply safety checks (interval, pulse, limits)
  P-->>E: allow/deny
  E-->>M: JSON response
  M-->>C: MCP tool result
```

## Repo layout

| Path | Role |
|------|------|
| `firmware/` | PlatformIO (Arduino) for classic ESP32 — profiles `sprout` and `desk_lamp` |
| `bridge/` | MCP stdio server → forwards to the device HTTP API |
| `schemas/` | JSON schema for device state (`sprout-state.v1.json`) |

## Setup steps

1. Copy `firmware/src/secrets.h.example` to `firmware/src/secrets.h`. Put your Wi‑Fi name, Wi‑Fi password, and a long random token in that file.

2. Open `firmware/src/config.h`. Change pin numbers if your wiring is different.

3. Optional: in `firmware/src/secrets.h`, set `SPROUT_OUTBOUND_URL` to your server URL (`https://...` or `http://...`). Set `SPROUT_OUTBOUND_TOKEN` if your server expects `Authorization: Bearer ...`. Leave the URL empty to turn this off. The device POSTs the same JSON as `/api/v1/state` every `SPROUT_OUTBOUND_INTERVAL_MS` (default 5 minutes in `config.h`). The HTTP work runs on a **background FreeRTOS task** so `loop()` stays responsive. For HTTPS without `setInsecure()`, set `SPROUT_OUTBOUND_TLS_INSECURE` to `0` and define `SPROUT_OUTBOUND_CA_CERT` as a PEM string (see `secrets.h.example`).

4. Install PlatformIO. In a terminal, go to the `firmware` folder. Run `pio run -e sprout -t upload` for the plant. Run `pio run -e desk_lamp -t upload` for the lamp.

5. Plug in the board. Wait for Wi‑Fi. Read the IP address from the serial monitor (115200 baud).

6. On your computer, go to the `bridge` folder. Run `npm install`. Run `npm test` — this runs unit tests plus an **E2E** test that starts a mock device HTTP server and drives the real MCP bridge over stdio (no ESP32 needed). To also hit a real board, set `SPROUT_TEST_DEVICE_BASE_URL` and `SPROUT_TEST_DEVICE_TOKEN` and run `npm test` again.

7. Set `SPROUT_DEVICE_BASE_URL` to `http://` plus the IP from step 5. Set `SPROUT_DEVICE_TOKEN` to the same token as in `secrets.h`. You can copy the names from `bridge/env.example`.

8. For two boards, copy `bridge/devices.example.json` to `bridge/devices.json`. Fill in both URLs and tokens. Set `SPROUT_DEVICES_PATH` to the full path of `devices.json`.

9. In Claude Desktop, add an MCP server: command `node`, args: full path to `bridge/src/index.mjs`, env: the variables from step 7 or 8.

10. Test the device without Claude:

    `curl -H "Authorization: Bearer YOUR_TOKEN" http://DEVICE_IP/api/v1/state`

11. Optional journal: set `NOTION_TOKEN` and `NOTION_PAGE_ID` in the same env block as the bridge. Use tool `sprout_append_journal` from Claude.
