import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import test from "node:test";

const __dirname = path.dirname(fileURLToPath(import.meta.url));

test("state sample fixture parses and has required fields", () => {
  const raw = fs.readFileSync(path.join(__dirname, "fixtures/state-sample.json"), "utf8");
  const o = JSON.parse(raw);
  assert.equal(o.schema_version, 1);
  assert.ok(typeof o.profile === "string");
  assert.ok("sensors" in o && "actuators" in o && "recommendations" in o);
  assert.ok(Array.isArray(o.recommendations));
});
