import assert from "node:assert/strict";
import fs from "node:fs";
import os from "node:os";
import path from "node:path";
import test from "node:test";

import { buildDeviceRequestUrl, deviceFetch, readDevicesFile, resolveDevice } from "../src/sproutClient.mjs";

test("buildDeviceRequestUrl joins base and path", () => {
  assert.equal(buildDeviceRequestUrl("http://192.168.1.1", "/api/v1/state"), "http://192.168.1.1/api/v1/state");
  assert.equal(buildDeviceRequestUrl("http://192.168.1.1/", "/api/v1/state"), "http://192.168.1.1/api/v1/state");
  assert.equal(buildDeviceRequestUrl("http://192.168.1.1", "api/v1/health"), "http://192.168.1.1/api/v1/health");
});

test("resolveDevice uses env baseUrl and strips trailing slash", () => {
  const env = {
    SPROUT_DEVICE_BASE_URL: "http://192.168.1.10/",
    SPROUT_DEVICE_TOKEN: "tok",
  };
  const d = resolveDevice(undefined, env);
  assert.equal(d.baseUrl, "http://192.168.1.10");
  assert.equal(d.token, "tok");
  assert.equal(d.key, "default");
});

test("resolveDevice uses explicit device id key with env mode", () => {
  const env = {
    SPROUT_DEVICE_BASE_URL: "http://x",
    SPROUT_DEVICE_TOKEN: "t",
  };
  const d = resolveDevice("ignored-key", env);
  assert.equal(d.key, "ignored-key");
});

test("resolveDevice reads devices file", () => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), "sprout-test-"));
  const p = path.join(dir, "d.json");
  fs.writeFileSync(
    p,
    JSON.stringify({
      default_device: "a",
      devices: {
        a: { baseUrl: "http://a.local/", token: "ta" },
        b: { baseUrl: "http://b.local", token: "tb" },
      },
    })
  );
  const env = { SPROUT_DEVICES_PATH: p };
  assert.deepEqual(resolveDevice(undefined, env), { key: "a", baseUrl: "http://a.local", token: "ta" });
  assert.deepEqual(resolveDevice("b", env), { key: "b", baseUrl: "http://b.local", token: "tb" });
  fs.rmSync(dir, { recursive: true });
});

test("resolveDevice throws for missing device in file", () => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), "sprout-test-"));
  const p = path.join(dir, "d.json");
  fs.writeFileSync(p, JSON.stringify({ default_device: "x", devices: {} }));
  const env = { SPROUT_DEVICES_PATH: p };
  assert.throws(() => resolveDevice("x", env), /missing baseUrl/);
  fs.rmSync(dir, { recursive: true });
});

test("readDevicesFile returns null when path unset", () => {
  assert.equal(readDevicesFile({}), null);
});

test("readDevicesFile returns null for invalid JSON", () => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), "sprout-test-"));
  const p = path.join(dir, "bad.json");
  fs.writeFileSync(p, "{not json");
  assert.equal(readDevicesFile({ SPROUT_DEVICES_PATH: p }), null);
  fs.rmSync(dir, { recursive: true });
});

test("resolveDevice throws when env not configured", () => {
  assert.throws(() => resolveDevice(undefined, {}), /Configure SPROUT_DEVICE/);
});

test("deviceFetch builds request (mocked)", async () => {
  const calls = [];
  const mockFetch = async (url, init) => {
    calls.push({ url, init });
    return {
      ok: true,
      status: 200,
      text: async () => '{"ok":true}',
    };
  };
  const dev = { baseUrl: "http://h", token: "secret" };
  const { res, text } = await deviceFetch(dev, "GET", "/api/v1/state", {}, mockFetch);
  assert.equal(res.status, 200);
  assert.equal(text, '{"ok":true}');
  assert.equal(calls.length, 1);
  assert.equal(calls[0].url, "http://h/api/v1/state");
  assert.equal(calls[0].init.method, "GET");
  assert.equal(calls[0].init.headers.Authorization, "Bearer secret");
  assert.ok(calls[0].init.signal, "fetch should receive AbortSignal for timeout");
});

test("deviceFetch POST json body", async () => {
  const mockFetch = async (url, init) => {
    assert.equal(init.body, JSON.stringify({ duration_ms: 1000 }));
    assert.equal(init.headers["Content-Type"], "application/json");
    return { ok: true, status: 200, text: async () => "{}" };
  };
  const dev = { baseUrl: "http://h", token: "t" };
  await deviceFetch(dev, "POST", "/api/v1/actuate/water", { json: { duration_ms: 1000 } }, mockFetch);
});
