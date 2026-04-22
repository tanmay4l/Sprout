import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import test from "node:test";
import Ajv2020 from "ajv/dist/2020.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const repoRoot = path.join(__dirname, "..", "..");
const stateFixturePath = path.join(__dirname, "fixtures", "state-sample.json");
const stateSchemaPath = path.join(repoRoot, "schemas", "sprout-state.v1.json");

test("state sample fixture parses and has required fields", () => {
  const raw = fs.readFileSync(stateFixturePath, "utf8");
  const o = JSON.parse(raw);
  assert.equal(o.schema_version, 1);
  assert.ok(typeof o.profile === "string");
  assert.ok("sensors" in o && "actuators" in o && "recommendations" in o);
  assert.ok(Array.isArray(o.recommendations));
});

test("state sample fixture matches JSON schema", () => {
  const fixture = JSON.parse(fs.readFileSync(stateFixturePath, "utf8"));
  const schema = JSON.parse(fs.readFileSync(stateSchemaPath, "utf8"));
  const ajv = new Ajv2020({ allErrors: true });
  const validate = ajv.compile(schema);
  const ok = validate(fixture);
  assert.equal(ok, true, ajv.errorsText(validate.errors, { separator: "\n" }));
});
