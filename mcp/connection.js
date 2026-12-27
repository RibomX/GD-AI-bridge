// Which game the adapter talks to: the one on this PC (default) or a phone on the same Wi-Fi.
// A paired phone is remembered in a file in the home folder, so the code is needed only once.
import fs from "node:fs";
import os from "node:os";
import path from "node:path";

const PC_URL = process.env.GD_BRIDGE_URL ?? "http://127.0.0.1:7312";
const FILE = process.env.GD_BRIDGE_STATE ?? path.join(os.homedir(), ".gd-ai-bridge.json");
const DEFAULT_PORT = 7312;

let state = load();

function load() {
  try {
    const s = JSON.parse(fs.readFileSync(FILE, "utf8"));
    return s && typeof s === "object" ? s : {};
  } catch {
    return {};
  }
}

function save() {
  // The token lets anyone on the Wi-Fi edit levels, so only this user may read the file.
  fs.writeFileSync(FILE, JSON.stringify(state, null, 2), { mode: 0o600 });
}

export const isPhone = () => state.target === "phone" && Boolean(state.phone?.token);
export const baseUrl = () => (isPhone() ? state.phone.url : PC_URL);
export const authHeaders = () => (isPhone() ? { Authorization: `Bearer ${state.phone.token}` } : {});

// "192.168.1.23", "192.168.1.23:7312" or "http://192.168.1.23:7312" -> base URL.
// Only private network addresses: the connection isn't encrypted, so it must not leave the home network.
export function phoneUrl(address) {
  const m = /^(?:http:\/\/)?(\d{1,3})\.(\d{1,3})\.(\d{1,3})\.(\d{1,3})(?::(\d{1,5}))?\/?$/.exec(address.trim());
  if (!m) throw new Error("The address must look like 192.168.1.23 - it is shown in the game's AI panel.");
  const ip = m.slice(1, 5).map(Number);
  const port = Number(m[5] ?? DEFAULT_PORT);
  const [a, b] = ip;
  const isPrivate = a === 10 || a === 127 || (a === 192 && b === 168) || (a === 172 && b >= 16 && b <= 31);
  if (ip.some((n) => n > 255) || port < 1 || port > 65535) throw new Error(`"${address}" isn't a valid address.`);
  if (!isPrivate) throw new Error("That isn't a home network address. The phone and this PC must be on the same Wi-Fi.");
  return `http://${ip.join(".")}:${port}`;
}

async function request(url, options) {
  try {
    return await fetch(url, { ...options, signal: AbortSignal.timeout(8000) });
  } catch {
    throw new Error(
      `No answer from ${new URL(url).host}. Check that the phone is on the same Wi-Fi as this PC, Geometry Dash is open ` +
        "on the screen, and 'Allow Wi-Fi connection' is on in the mod settings.",
    );
  }
}

// Pair with a code, or without one switch back to an already paired phone (whose address may have changed).
export async function connectPhone(address, code) {
  const url = address ? phoneUrl(address) : state.phone?.url;
  if (!url) throw new Error("Ask the user for the address and the code: in the game's editor, tap the AI button to see them.");

  let token = state.phone?.token;
  if (code) {
    const res = await request(url + "/pair", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ code: String(code).replace(/\D/g, "") }),
    });
    const data = await res.json().catch(() => ({}));
    if (!res.ok || !data.token) throw new Error(data.error ?? `Pairing failed (HTTP ${res.status})`);
    token = data.token;
  }
  if (!token) throw new Error("This phone isn't paired yet. Ask the user for the code shown in the game's AI panel.");

  const res = await request(url + "/status", { headers: { Authorization: `Bearer ${token}` } });
  if (res.status === 401) throw new Error("The phone doesn't know this PC any more. Ask the user for the code shown in the game's AI panel.");
  const status = await res.json().catch(() => ({}));
  if (!res.ok) throw new Error(status.error ?? `HTTP ${res.status}`);

  state = { target: "phone", phone: { url, token } };
  save();
  return status;
}

// Keeps the pairing, so switching back to the phone needs no new code.
export function usePc() {
  state = { ...state, target: "pc" };
  save();
}
