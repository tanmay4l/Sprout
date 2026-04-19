import fs from "node:fs";
import path from "node:path";

import { DEVICE_HTTP_TIMEOUT_MS } from "./constants.js";

/** @param {Record<string, string | undefined>} [env] */
export function readDevicesFile(env = process.env) {
  const p = env.SPROUT_DEVICES_PATH;
  if (!p) return null;
  const abs = path.isAbsolute(p) ? p : path.join(process.cwd(), p);
  try {
    const raw = fs.readFileSync(abs, "utf8");
    return JSON.parse(raw);
  } catch {
    return null;
  }
}


export function buildDeviceRequestUrl(baseUrl, pathname) {
  const base = String(baseUrl).replace(/\/+$/, "");
  const p = pathname.startsWith("/") ? pathname : `/${pathname}`;
  return new URL(p, `${base}/`).toString();
}

/** @param {string | undefined} deviceId @param {Record<string, string | undefined>} [env] */
export function resolveDevice(deviceId, env = process.env) {
  const file = readDevicesFile(env);
  if (file) {
    const key = deviceId || file.default_device || "sprout";
    const d = file.devices?.[key];
    if (!d?.baseUrl || !d?.token) {
      throw new Error(`Device '${key}' missing baseUrl/token in SPROUT_DEVICES_PATH file`);
    }
    return { key, baseUrl: String(d.baseUrl).replace(/\/$/, ""), token: String(d.token) };
  }
  const baseUrl = env.SPROUT_DEVICE_BASE_URL;
  const token = env.SPROUT_DEVICE_TOKEN;
  if (!baseUrl || !token) {
    throw new Error(
      "Configure SPROUT_DEVICE_BASE_URL + SPROUT_DEVICE_TOKEN, or set SPROUT_DEVICES_PATH to a JSON file (see devices.example.json)."
    );
  }
  return {
    key: deviceId || "default",
    baseUrl: baseUrl.replace(/\/$/, ""),
    token: String(token),
  };
}

/**
 * @param {{ baseUrl: string, token: string }} dev
 * @param {string} method
 * @param {string} pathname
 * @param {object} [opts]
 * @param {typeof fetch} [fetchFn]
 */
export async function deviceFetch(dev, method, pathname, opts = {}, fetchFn = globalThis.fetch) {
  const url = buildDeviceRequestUrl(dev.baseUrl, pathname);
  const headers = {
    Authorization: `Bearer ${dev.token}`,
    Accept: "application/json",
    ...opts.headers,
  };
  let body = undefined;
  if (opts.json !== undefined) {
    headers["Content-Type"] = "application/json";
    body = JSON.stringify(opts.json);
  }
  const signal =
    opts.signal ?? (typeof AbortSignal !== "undefined" && AbortSignal.timeout
      ? AbortSignal.timeout(DEVICE_HTTP_TIMEOUT_MS)
      : undefined);
  const res = await fetchFn(url, { method, headers, body, signal });
  const text = await res.text();
  return { res, text };
}

/** @param {Record<string, string | undefined>} [env] */
export async function notionAppendParagraph(pageId, plainText, env = process.env, fetchFn = globalThis.fetch) {
  const token = env.NOTION_TOKEN;
  if (!token) throw new Error("NOTION_TOKEN is not set");
  const url = `https://api.notion.com/v1/blocks/${pageId}/children`;
  const signal =
    typeof AbortSignal !== "undefined" && AbortSignal.timeout
      ? AbortSignal.timeout(DEVICE_HTTP_TIMEOUT_MS)
      : undefined;
  const res = await fetchFn(url, {
    method: "POST",
    signal,
    headers: {
      Authorization: `Bearer ${token}`,
      "Notion-Version": "2022-06-28",
      "Content-Type": "application/json",
    },
    body: JSON.stringify({
      children: [
        {
          object: "block",
          type: "paragraph",
          paragraph: {
            rich_text: [{ type: "text", text: { content: plainText } }],
          },
        },
      ],
    }),
  });
  const text = await res.text();
  if (!res.ok) {
    throw new Error(`Notion API error ${res.status}: ${text}`);
  }
  return text;
}
