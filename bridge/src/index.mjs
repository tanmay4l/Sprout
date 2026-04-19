import process from "node:process";

import { McpServer } from "@modelcontextprotocol/sdk/server/mcp.js";
import { StdioServerTransport } from "@modelcontextprotocol/sdk/server/stdio.js";

import { registerSproutTools } from "./registerSproutTools.mjs";

async function main() {
  const server = new McpServer({ name: "sprout-bridge", version: "0.1.0" }, { capabilities: {} });
  registerSproutTools(server);
  const transport = new StdioServerTransport();
  await server.connect(transport);
}

main().catch((err) => {
  console.error(err);
  process.exit(1);
});
