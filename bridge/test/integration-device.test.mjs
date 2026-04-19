import assert from "node:assert/strict";
import test from "node:test";

import { deviceFetch, resolveDevice } from "../src/sproutClient.mjs";

const base = process.env.SPROUT_TEST_DEVICE_BASE_URL;
const token = process.env.SPROUT_TEST_DEVICE_TOKEN;

test(
  "live GET /api/v1/state (set SPROUT_TEST_DEVICE_BASE_URL and SPROUT_TEST_DEVICE_TOKEN to run)",
  { skip: !base || !token },
  async () => {
    const dev = resolveDevice(undefined, {
      SPROUT_DEVICE_BASE_URL: base,
      SPROUT_DEVICE_TOKEN: token,
    });
    const { res, text } = await deviceFetch(dev, "GET", "/api/v1/state");
    assert.ok(res.ok, `HTTP ${res.status}: ${text}`);
    const j = JSON.parse(text);
    assert.equal(j.schema_version, 1);
    assert.ok(j.profile === "sprout" || j.profile === "desk_lamp");
  }
);
