import process from "node:process";

import { z } from "zod";

import { deviceFetch, notionAppendParagraph, readDevicesFile, resolveDevice } from "./sproutClient.mjs";

function asToolError(err) {
  const message = err instanceof Error ? err.message : String(err);
  return { isError: true, content: [{ type: "text", text: message }] };
}

async function safeTool(handler) {
  try {
    return await handler();
  } catch (err) {
    return asToolError(err);
  }
}

/** @param {object} server MCP server from @modelcontextprotocol/sdk */
export function registerSproutTools(server) {
  server.registerTool(
    "sprout_get_state",
    {
      description:
        "GET /api/v1/state from the Sprout-class device (live LAN JSON). Use this before claiming anything about sensors.",
      inputSchema: { device: z.string().optional() },
    },
    async (args) =>
      safeTool(async () => {
        const dev = resolveDevice(args?.device);
        const { res, text } = await deviceFetch(dev, "GET", "/api/v1/state");
        if (!res.ok) {
          return {
            isError: true,
            content: [{ type: "text", text: `HTTP ${res.status} from ${dev.baseUrl}: ${text}` }],
          };
        }
        return { content: [{ type: "text", text }] };
      })
  );

  server.registerTool(
    "sprout_get_health",
    {
      description: "GET /api/v1/health — uptime / heap / Wi-Fi RSSI.",
      inputSchema: { device: z.string().optional() },
    },
    async (args) =>
      safeTool(async () => {
        const dev = resolveDevice(args?.device);
        const { res, text } = await deviceFetch(dev, "GET", "/api/v1/health");
        if (!res.ok) {
          return {
            isError: true,
            content: [{ type: "text", text: `HTTP ${res.status}: ${text}` }],
          };
        }
        return { content: [{ type: "text", text }] };
      })
  );

  server.registerTool(
    "sprout_water",
    {
      description: "POST /api/v1/actuate/water — still subject to firmware pump governor.",
      inputSchema: {
        device: z.string().optional(),
        duration_ms: z.number().int().positive().max(5000).optional(),
      },
    },
    async (args) =>
      safeTool(async () => {
        const dev = resolveDevice(args?.device);
        const body = {};
        if (args?.duration_ms != null) body.duration_ms = args.duration_ms;
        const { res, text } = await deviceFetch(dev, "POST", "/api/v1/actuate/water", { json: body });
        if (!res.ok) {
          return {
            isError: true,
            content: [{ type: "text", text: `HTTP ${res.status}: ${text}` }],
          };
        }
        return { content: [{ type: "text", text }] };
      })
  );

  server.registerTool(
    "sprout_set_thresholds",
    {
      description: "POST /api/v1/config/thresholds (e.g. soil_moisture_percent_min, device_id).",
      inputSchema: {
        device: z.string().optional(),
        soil_moisture_percent_min: z.number().optional(),
        device_id: z.string().optional(),
      },
    },
    async (args) =>
      safeTool(async () => {
        const dev = resolveDevice(args?.device);
        const body = {};
        if (args?.soil_moisture_percent_min != null) body.soil_moisture_percent_min = args.soil_moisture_percent_min;
        if (args?.device_id) body.device_id = args.device_id;
        const { res, text } = await deviceFetch(dev, "POST", "/api/v1/config/thresholds", { json: body });
        if (!res.ok) {
          return {
            isError: true,
            content: [{ type: "text", text: `HTTP ${res.status}: ${text}` }],
          };
        }
        return { content: [{ type: "text", text: res.status === 204 ? "{}" : text }] };
      })
  );

  server.registerTool(
    "sprout_set_calibration",
    {
      description: "POST /api/v1/config/calibration — soil_adc_air vs soil_adc_water two-point mapping.",
      inputSchema: {
        device: z.string().optional(),
        soil_adc_air: z.number().int(),
        soil_adc_water: z.number().int(),
      },
    },
    async (args) =>
      safeTool(async () => {
        const dev = resolveDevice(args?.device);
        const { res, text } = await deviceFetch(dev, "POST", "/api/v1/config/calibration", {
          json: { soil_adc_air: args.soil_adc_air, soil_adc_water: args.soil_adc_water },
        });
        if (!res.ok) {
          return {
            isError: true,
            content: [{ type: "text", text: `HTTP ${res.status}: ${text}` }],
          };
        }
        return { content: [{ type: "text", text: res.status === 204 ? "{}" : text }] };
      })
  );

  server.registerTool(
    "sprout_set_mood_override",
    {
      description: "POST /api/v1/actuate/mood — short TTL NeoPixel override for demos.",
      inputSchema: {
        device: z.string().optional(),
        label: z.enum(["happy", "thirsty", "stressed"]).optional().default("happy"),
        override_ms: z.number().int().positive().max(600000).optional(),
      },
    },
    async (args) =>
      safeTool(async () => {
        const dev = resolveDevice(args?.device);
        const body = { label: args.label };
        if (args?.override_ms != null) body.override_ms = args.override_ms;
        const { res, text } = await deviceFetch(dev, "POST", "/api/v1/actuate/mood", { json: body });
        if (!res.ok) {
          return {
            isError: true,
            content: [{ type: "text", text: `HTTP ${res.status}: ${text}` }],
          };
        }
        return { content: [{ type: "text", text: res.status === 204 ? "{}" : text }] };
      })
  );

  server.registerTool(
    "sprout_lamp_set",
    {
      description: "POST /api/v1/actuate/lamp — desk_lamp profile only (toggle relay/bulb).",
      inputSchema: {
        device: z.string().optional(),
        on: z.boolean(),
      },
    },
    async (args) =>
      safeTool(async () => {
        const dev = resolveDevice(args?.device);
        const { res, text } = await deviceFetch(dev, "POST", "/api/v1/actuate/lamp", { json: { on: args.on } });
        if (!res.ok) {
          return {
            isError: true,
            content: [{ type: "text", text: `HTTP ${res.status}: ${text}` }],
          };
        }
        return { content: [{ type: "text", text }] };
      })
  );

  server.registerTool(
    "sprout_append_journal",
    {
      description:
        "Append a paragraph block to a Notion page (NOTION_TOKEN + NOTION_PAGE_ID on this machine).",
      inputSchema: { entry: z.string().min(1).describe("Plain-text journal entry for today.") },
    },
    async (args) =>
      safeTool(async () => {
        const pageId = process.env.NOTION_PAGE_ID;
        if (!pageId) throw new Error("NOTION_PAGE_ID is not set");
        const out = await notionAppendParagraph(pageId, args.entry);
        return { content: [{ type: "text", text: out }] };
      })
  );

  server.registerResource(
    "sprout_device",
    "sprout://device",
    {
      title: "Sprout bridge metadata",
      description: "Static hints for prompts (not live telemetry).",
      mimeType: "application/json",
    },
    async (_uri, _extra) => {
      const devicesOk = Boolean(readDevicesFile());
      const meta = {
        bridge: "sprout-mcp-bridge",
        configured_via: devicesOk ? "SPROUT_DEVICES_PATH" : "SPROUT_DEVICE_BASE_URL",
        notion: Boolean(process.env.NOTION_TOKEN && process.env.NOTION_PAGE_ID),
      };
      return {
        contents: [{ uri: "sprout://device", mimeType: "application/json", text: JSON.stringify(meta, null, 2) }],
      };
    }
  );
}
