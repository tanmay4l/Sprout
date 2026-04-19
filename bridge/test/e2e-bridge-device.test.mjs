/**
 * E2E: mock ESP32 HTTP API + real MCP bridge (stdio) + official MCP Client.
 */
import assert from "node:assert/strict";
import { createServer } from "node:http";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import test from "node:test";

import { Client } from "@modelcontextprotocol/sdk/client/index.js";
import { StdioClientTransport } from "@modelcontextprotocol/sdk/client/stdio.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const bridgeRoot = path.join(__dirname, "..");
const stateFixture = fs.readFileSync(path.join(__dirname, "fixtures", "state-sample.json"), "utf8");

const E2E_TOKEN = "e2e-test-bearer-token";

function authOk(req) {
  const h = req.headers.authorization || "";
  return h === `Bearer ${E2E_TOKEN}`;
}

function startMockDevice() {
  const server = createServer((req, res) => {
    if (!authOk(req)) {
      res.writeHead(401, { "Content-Type": "application/json" });
      res.end(JSON.stringify({ error: "unauthorized" }));
      return;
    }
    if (req.method === "GET" && req.url === "/api/v1/state") {
      res.writeHead(200, { "Content-Type": "application/json" });
      res.end(stateFixture);
      return;
    }
    if (req.method === "GET" && req.url === "/api/v1/health") {
      res.writeHead(200, { "Content-Type": "application/json" });
      res.end(JSON.stringify({ schema_version: 1, profile: "sprout", uptime_ms: 500, heap_free: 100000, wifi_rssi_dbm: -55 }));
      return;
    }
    if (req.method === "POST" && req.url === "/api/v1/actuate/water") {
      res.writeHead(200, { "Content-Type": "application/json" });
      res.end(JSON.stringify({ started: true, duration_ms: 1500 }));
      return;
    }
    res.writeHead(404, { "Content-Type": "application/json" });
    res.end(JSON.stringify({ error: "not_found" }));
  });
  return new Promise((resolve, reject) => {
    server.listen(0, "127.0.0.1", () => {
      const addr = server.address();
      const port = typeof addr === "object" && addr ? addr.port : 0;
      resolve({ server, port });
    });
    server.on("error", reject);
  });
}

test("E2E: MCP bridge stdio → HTTP mock device (state, health, water)", async () => {
  const { server, port } = await startMockDevice();
  const baseUrl = `http://127.0.0.1:${port}`;

  const env = { ...process.env };
  delete env.SPROUT_DEVICES_PATH;
  env.SPROUT_DEVICE_BASE_URL = baseUrl;
  env.SPROUT_DEVICE_TOKEN = E2E_TOKEN;

  const transport = new StdioClientTransport({
    command: process.execPath,
    args: [path.join(bridgeRoot, "src", "index.mjs")],
    cwd: bridgeRoot,
    env,
  });

  const client = new Client({ name: "sprout-e2e", version: "0.0.0" }, { capabilities: {} });

  try {
    await client.connect(transport);

    const { tools } = await client.listTools();
    const names = tools.map((t) => t.name);
    assert.ok(names.includes("sprout_get_state"), `missing sprout_get_state, got: ${names.join(",")}`);
    assert.ok(names.includes("sprout_get_health"));
    assert.ok(names.includes("sprout_water"));

    const state = await client.callTool({ name: "sprout_get_state", arguments: {} });
    assert.equal(state.isError, undefined);
    const stateText = state.content?.[0]?.text;
    assert.ok(stateText, "expected text content");
    const parsed = JSON.parse(stateText);
    assert.equal(parsed.schema_version, 1);
    assert.equal(parsed.profile, "sprout");

    const health = await client.callTool({ name: "sprout_get_health", arguments: {} });
    const healthText = health.content?.[0]?.text;
    const hp = JSON.parse(healthText);
    assert.equal(hp.wifi_rssi_dbm, -55);

    const water = await client.callTool({
      name: "sprout_water",
      arguments: { duration_ms: 1500 },
    });
    const wt = JSON.parse(water.content?.[0]?.text);
    assert.equal(wt.started, true);
  } finally {
    await client.close().catch(() => {});
    server.close();
    await new Promise((r) => server.once("close", r));
  }
});
