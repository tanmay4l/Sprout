import assert from "node:assert/strict";
import test from "node:test";

import { McpServer } from "@modelcontextprotocol/sdk/server/mcp.js";

import { registerSproutTools } from "../src/registerSproutTools.mjs";

test("registerSproutTools wires tools onto McpServer without throwing", () => {
  const server = new McpServer({ name: "sprout-test", version: "0.0.0" }, { capabilities: {} });
  assert.doesNotThrow(() => registerSproutTools(server));
});
