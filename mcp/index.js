#!/usr/bin/env node
// MCP adapter for the GD AI Bridge mod: exposes the mod's local HTTP API as MCP tools.
import { McpServer } from "@modelcontextprotocol/sdk/server/mcp.js";
import { StdioServerTransport } from "@modelcontextprotocol/sdk/server/stdio.js";
import { z } from "zod";
import * as offline from "./offline.js";
import * as connection from "./connection.js";

// Android stops a game that isn't on the screen, so a phone goes silent whenever it locks or the user
// opens another app. Give it a moment to come back. Most AI apps give up on a tool after 60 s.
const PHONE_PATIENCE_MS = 40_000;
const NOT_CONNECTED = new Set(["UND_ERR_CONNECT_TIMEOUT", "ECONNREFUSED", "EHOSTUNREACH", "ENETUNREACH", "ETIMEDOUT"]);

// Retries only while no connection was made: a request that was sent may already have changed the level.
async function fetchPatiently(url, options) {
  const deadline = Date.now() + (connection.isPhone() ? PHONE_PATIENCE_MS : 0);
  while (true) {
    try {
      return await fetch(url, options);
    } catch (e) {
      const notSent = NOT_CONNECTED.has(e.cause?.code);
      if (!notSent) throw Object.assign(e, { maybeApplied: options.method !== "GET" });
      if (Date.now() >= deadline) throw e;
      await new Promise((r) => setTimeout(r, 1000));
    }
  }
}

async function send(method, path, body) {
  const res = await fetchPatiently(connection.baseUrl() + path, {
    method,
    headers: { ...connection.authHeaders(), ...(body ? { "Content-Type": "application/json" } : {}) },
    body: body ? JSON.stringify(body) : undefined,
  });
  const data = await res.json();
  if (!res.ok) throw Object.assign(new Error(data.error ?? `HTTP ${res.status}`), { answered: true });
  return data;
}

const PHONE_SILENT =
  "The phone doesn't answer: it is probably locked or shows another app, and Android stops the game then. Ask the user to open " +
  "Geometry Dash with the level again, then try again. If its address changed, ask for the new one (AI button in the editor) " +
  "and call gd_connect_phone; to work on this PC instead, call gd_connect_pc.";

function phoneError(e) {
  const unsure = "The phone went silent during this request, so the change may or may not have been made. Check with gd_map or gd_status before repeating it. ";
  return Object.assign(new Error((e.maybeApplied ? unsure : "") + PHONE_SILENT), { phoneSilent: true });
}

// Live: talk to the mod. If the game is closed, edit the save file instead (offline mode, PC only).
async function call(method, path, body) {
  try {
    return await send(method, path, body);
  } catch (e) {
    if (e.answered) throw e;
    if (connection.isPhone()) throw phoneError(e);
    if (offline.isGameRunning()) {
      throw new Error(`Geometry Dash is running but the mod doesn't answer at ${connection.baseUrl()}. Is GD AI Bridge installed and enabled?`);
    }
    return offline.request(method, path, body ?? {});
  }
}

// Features that need the running game (chat, screenshot): no offline fallback.
async function callLive(method, path, body) {
  try {
    return await send(method, path, body);
  } catch (e) {
    if (e.answered) throw e;
    if (connection.isPhone()) throw phoneError(e);
    throw new Error("Geometry Dash isn't running (or the GD AI Bridge mod isn't installed). This needs the game open in the editor.");
  }
}

// Level management only makes sense offline; live, the open level is whatever the editor shows.
async function callOffline(method, path, body) {
  if (connection.isPhone()) throw new Error("Not possible on a phone: open or create the level in the game yourself.");
  const live = await fetch(connection.baseUrl() + "/status").then(() => true, () => false);
  if (live) throw new Error("The game is running. Open the level in the editor yourself, or close the game to manage levels offline.");
  if (offline.isGameRunning()) throw new Error("Geometry Dash is running. Close it completely to manage levels offline.");
  return offline.request(method, path, body ?? {});
}

function query(params) {
  const entries = Object.entries(params).filter(([, v]) => v !== undefined);
  return entries.length ? "?" + new URLSearchParams(entries.map(([k, v]) => [k, String(v)])) : "";
}

const result = (data) => ({ content: [{ type: "text", text: JSON.stringify(data) }] });

// Sent to the AI when it connects, so users don't have to know any special phrase.
const INSTRUCTIONS =
  "Tools for building Geometry Dash levels in the user's editor. The user can also write to you from an AI chat inside the game. " +
  "When the user says they want to work in Geometry Dash / GD (e.g. 'GD', 'let's work in GD', 'listen to the GD chat'), call " +
  "gd_wait_message and keep listening as its description explains. When the user gives you a GD task here instead, do it, answer " +
  "here, then also call gd_wait_message so they can go on from the game - unless they said not to listen. " +
  "When the user wants to work on a phone or gives an address and a code, call gd_connect_phone; if the address or code is " +
  "missing, ask for them: they are shown in the game after tapping the AI button in the editor.";

const server = new McpServer({ name: "gd-ai-bridge", version: "0.4.0" }, { instructions: INSTRUCTIONS });

function tool(name, description, inputSchema, run) {
  server.registerTool(name, { description, inputSchema }, async (args) => {
    try {
      const out = await run(args);
      return out?.mcpContent ? { content: out.mcpContent } : result(out);
    } catch (e) {
      return { content: [{ type: "text", text: e.message }], isError: true };
    }
  });
}

const objectSchema = z.object({
  id: z.number().int().describe("GD object ID, e.g. 1 = default block, 8 = spike. See gd_reference for more"),
  x: z.number().describe("X position. 1 block = 30 units; grid cell centers are 15, 45, 75..."),
  y: z.number().describe("Y position, same units as x; 15 = first row above the ground"),
  rotation: z.number().optional().describe("Degrees, clockwise"),
  scale: z.number().optional(),
  scale_x: z.number().optional(),
  scale_y: z.number().optional(),
  flip_x: z.boolean().optional(),
  flip_y: z.boolean().optional(),
  groups: z.array(z.number().int()).optional().describe("Group IDs (for triggers)"),
  props: z
    .record(z.string(), z.union([z.string(), z.number()]))
    .optional()
    .describe("Any other raw GD object property by key, e.g. {\"21\": 3} = main color channel 3"),
});

// Same fields minus the position, for tools that place many copies of one object.
const templateFields = objectSchema.omit({ x: true, y: true }).shape;

// Which objects a tool acts on: explicit uids, or everything inside an area.
const targetFields = {
  uids: z.array(z.number().int()).optional(),
  region: z
    .object({
      x_min: z.number().optional(),
      x_max: z.number().optional(),
      y_min: z.number().optional(),
      y_max: z.number().optional(),
    })
    .optional()
    .describe("Alternative to uids: all objects inside this area"),
};

tool(
  "gd_status",
  "Check the connection: live (editor open: level name, object count, playtest state) or offline (game closed: " +
    "editing the save file directly; playtests and selection need the game).",
  {},
  async () => ({ device: connection.isPhone() ? "phone" : "pc", ...(await call("GET", "/status")) }),
);

tool(
  "gd_reference",
  "Coordinate system, common object IDs (blocks, spikes, pads, orbs, portals, triggers) and measured jump physics " +
    "(heights and lengths per speed, pads, orbs, ship). Call once before building.",
  {},
  async () => {
    const info = await call("GET", "/");
    // Offline there is no mod to ask, so fall back to the copy shipped with the adapter.
    const { units, common_object_ids, physics } = info.offline ? offline.REFERENCE : info;
    return { units, common_object_ids, physics };
  },
);

tool(
  "gd_list_levels",
  "List your local (created) levels and which one offline mode is working on. Offline only (game closed).",
  {},
  () => callOffline("GET", "/levels"),
);

tool(
  "gd_open_level",
  "Choose which local level to edit while the game is closed (by name). Offline only; live, the level open in " +
    "the editor is used. Without this, offline mode uses your most recently created level.",
  { name: z.string() },
  (a) => callOffline("POST", "/levels/open", a),
);

tool(
  "gd_export_level",
  "Save the level open in offline mode as a .gdlvl file (default: on the Desktop), which the user can import " +
    "in Geometry Dash 2.209+ even while the game is running. Offline only (game closed).",
  { path: z.string().optional().describe("Full file path; default Desktop\\<level name>.gdlvl") },
  (a) => callOffline("POST", "/levels/export", a),
);

tool(
  "gd_create_level",
  "Create a new empty local level and open it for editing. Offline only (game closed); it shows up at the top " +
    "of your Created levels next time you start the game.",
  { name: z.string() },
  (a) => callOffline("POST", "/levels/create", a),
);

tool(
  "gd_get_objects",
  "List objects in the open level, optionally only within an x range. Compact by default: " +
    "'uid,id,x,y[,rotation,scale_x,scale_y];...' (rotation/scale only when not default).",
  {
    x_min: z.number().optional(),
    x_max: z.number().optional(),
    offset: z.number().int().optional(),
    limit: z.number().int().optional().describe("Default 1000"),
    json: z.boolean().optional().describe("Full JSON per object instead of the compact format"),
    raw: z.boolean().optional().describe("JSON only: also return each object's raw GD save string"),
  },
  ({ json, raw, ...a }) =>
    call("GET", "/objects" + query({ ...a, raw: raw ? 1 : undefined, format: json || raw ? undefined : "compact" })),
);

tool(
  "gd_map",
  "ASCII map of a level area, one character per block (# block, ^ hazard, o orb, _ pad, P portal...). " +
    "The cheapest way to see the layout. Defaults to 60 x 12 blocks from x_min.",
  {
    x_min: z.number().optional(),
    x_max: z.number().optional(),
    y_min: z.number().optional(),
    y_max: z.number().optional(),
  },
  (a) => call("GET", "/map" + query(a)),
);

tool(
  "gd_get_selection",
  "List the objects the user currently has selected in the editor.",
  { raw: z.boolean().optional() },
  (a) => call("GET", "/selection" + query({ raw: a.raw ? 1 : undefined })),
);

tool(
  "gd_get_level_string",
  "Get the full raw level string (all objects and level settings) of the open level.",
  {},
  () => call("GET", "/level-string"),
);

tool(
  "gd_add_objects",
  "Add objects to the open level. All objects are added as a single undo step. Returns the new objects' uids.",
  {
    objects: z.array(objectSchema).optional(),
    raw: z.string().optional().describe("Alternative: raw GD object string, objects separated by ';'"),
  },
  (a) => call("POST", "/objects", a),
);

tool(
  "gd_fill",
  "Fill a rectangle with one object type (e.g. a wall or floor of blocks) in a single call. " +
    "Corners are object positions, e.g. x1=15,y1=15,x2=285,y2=75 fills 10x3 blocks. Single undo step.",
  {
    ...templateFields,
    x1: z.number(),
    y1: z.number(),
    x2: z.number(),
    y2: z.number(),
    step: z.number().optional().describe("Spacing, default 30 (one block)"),
    step_x: z.number().optional(),
    step_y: z.number().optional(),
  },
  (a) => call("POST", "/objects/fill", a),
);

tool(
  "gd_line",
  "Place one object type along a line, e.g. a row of spikes or a diagonal of orbs. Single undo step.",
  {
    ...templateFields,
    x1: z.number(),
    y1: z.number(),
    x2: z.number(),
    y2: z.number().optional().describe("Defaults to y1 (horizontal line)"),
    step: z.number().optional().describe("Spacing, default 30"),
    count: z.number().int().optional().describe("Alternative to step: exactly this many objects, evenly spaced"),
  },
  (a) => call("POST", "/objects/line", a),
);

tool(
  "gd_copy",
  "Duplicate objects (by uids or region) with an offset; 'times' repeats it, each copy shifted by dx,dy more. " +
    "Great for repeating a pattern. Single undo step.",
  { ...targetFields, dx: z.number(), dy: z.number().optional(), times: z.number().int().optional() },
  (a) => call("POST", "/objects/copy", a),
);

tool(
  "gd_move",
  "Move objects (by uids or region) by dx,dy. Keeps their uids. Single undo step.",
  { ...targetFields, dx: z.number(), dy: z.number().optional() },
  (a) => call("POST", "/objects/move", a),
);

tool(
  "gd_update",
  "Change properties of existing objects (by uids or region): id, position, rotation, scale, flip, groups, props. " +
    "The objects are replaced, so they get new uids (returned); undoing takes 2 steps.",
  { ...targetFields, set: objectSchema.partial() },
  (a) => call("POST", "/objects/update", a),
);

tool(
  "gd_delete_objects",
  "Delete objects by uids or inside a region. Single undo step.",
  targetFields,
  (a) => call("POST", "/objects/delete", a),
);

tool(
  "gd_select",
  "Select objects in the editor by uid so the user can see them. Empty list deselects all.",
  { uids: z.array(z.number().int()) },
  (a) => call("POST", "/select", a),
);

tool("gd_undo", "Undo the last editor action.", {}, () => call("POST", "/undo"));

tool(
  "gd_test",
  "Play the level automatically with a planned list of inputs and get the result: passed/died, where the player " +
    "died, which objects were next to it, progress % and the player's path ('x,y;...'). The game plays the inputs " +
    "itself at exact positions. Use it to check that a section is beatable, then fix the level or the inputs and retry. " +
    "A cube tap while airborne does nothing: read the path to see where the player lands, and press after landing " +
    "(or from the edge of a block).",
  {
    inputs: z
      .array(
        z.object({
          x: z.number().describe("Player x where the button is pressed"),
          release: z.number().optional().describe("Player x where it is released; omit for a short tap (one jump)"),
        }),
      )
      .optional()
      .describe("Button presses in order. Holding works for ship/wave/ufo and repeated cube jumps"),
    until_x: z.number().optional().describe("Counts as passed at this x. Default: just past the last object"),
    speed: z.number().optional().describe("Game speed while testing, 0.25-4 (default 1)"),
    timeout: z.number().optional().describe("Seconds before giving up (default 120)"),
    path_step: z.number().optional().describe("Record the path every N units of x (5-300, default 30)"),
  },
  (a) => call("POST", "/test", a),
);

tool(
  "gd_playtest",
  "Start or stop the editor playtest.",
  { action: z.enum(["start", "stop"]) },
  (a) => call("POST", "/playtest", a),
);

// Every wait costs the user one AI step, so wait long where the AI app is known to allow it
// (most give up on a tool after 60 s), and stop after a quiet quarter of an hour.
const QUIET_LIMIT_MS = 15 * 60 * 1000;
let quietSince = null;
const defaultWait = () => (server.server.getClientVersion()?.name === "claude-code" ? 280 : 50);

tool(
  "gd_wait_message",
  "Listen to the AI chat inside the Geometry Dash editor (the AI button). Waits until the user writes a message " +
    "there and returns it, with the level name and a few earlier messages. If nothing comes within the timeout it " +
    "returns message: null with a note that says whether to call it again. Workflow: call this, do what the message " +
    "asks with the other gd_ tools (send short progress with gd_chat_reply final=false on longer jobs), answer with " +
    "gd_chat_reply, then call gd_wait_message again. Keep looping until the user tells you to stop in the GD chat or here, " +
    "or the note says to stop.",
  { timeout: z.number().optional().describe("Seconds to wait (max 300). Leave it out unless waiting fails") },
  async (a) => {
    const started = Date.now();
    let data;
    try {
      data = await callLive("GET", "/chat/wait" + query({ timeout: a.timeout ?? defaultWait() }));
    } catch (e) {
      if (!e.phoneSilent) throw e;
      // Not a reason to stop: once the game is on the screen again, the conversation just goes on.
      data = { message: null, note: "The phone is locked or shows another app. Call gd_wait_message again to keep waiting for it." };
    }
    if (data.message !== null) {
      quietSince = null;
      return data;
    }
    quietSince ??= started;
    if (Date.now() - quietSince < QUIET_LIMIT_MS) return data;
    quietSince = null;
    return {
      message: null,
      note: "Nothing for 15 minutes. Stop listening now to save the user's usage, and tell them here to write 'GD' when they want to go on.",
    };
  },
);

tool(
  "gd_connect_phone",
  "Work with Geometry Dash on the user's Android phone instead of this PC, over the home Wi-Fi. Needs the address and the " +
    "6-digit code shown in the game on the phone (editor > AI button; 'Allow Wi-Fi connection' must be on in the mod settings). " +
    "If you don't have them, ask the user, never guess. The phone is remembered: next time call it without a code, or with only " +
    "a new address. After it connects, tell the user, then call gd_wait_message right away so they can write from the phone.",
  {
    address: z.string().optional().describe("As shown in the game, e.g. 192.168.1.23"),
    code: z.string().optional().describe("As shown in the game, e.g. 482 913"),
  },
  async (a) => {
    const status = await connection.connectPhone(a.address, a.code);
    return { connected: "phone", ...status, next: "Tell the user it's connected, then call gd_wait_message." };
  },
);

tool("gd_connect_pc", "Go back to Geometry Dash on this PC after gd_connect_phone.", {}, async () => {
  connection.usePc();
  return { connected: "pc" };
});

tool(
  "gd_chat_reply",
  "Answer the user in the AI chat inside the Geometry Dash editor. Write plain text, short and friendly, in the " +
    "user's language. final=false only updates the 'AI is working' status line (e.g. 'Building the ship part 2/3') " +
    "without ending your turn; the default final=true posts your answer and marks you as done.",
  { text: z.string(), final: z.boolean().optional() },
  (a) => callLive("POST", "/chat/reply", a),
);

tool(
  "gd_screenshot",
  "See the level: a picture of the editor view without the editor buttons. Optionally centered on another x / y " +
    "(the user's view doesn't move). Returns the image and the visible area in level coordinates.",
  { x: z.number().optional(), y: z.number().optional() },
  async (a) => {
    const data = await callLive("GET", "/screenshot" + query(a));
    return {
      mcpContent: [
        { type: "image", data: data.png_base64, mimeType: "image/png" },
        { type: "text", text: JSON.stringify({ visible_area: data.visible_area }) },
      ],
    };
  },
);

tool(
  "gd_get_level_settings",
  "Read the level settings: song, start mode and speed, mini/dual/flipped gravity, platformer, background, ground " +
    "and base colors (background, ground, line, ground2, middleground, middleground2).",
  {},
  () => callLive("GET", "/level-settings"),
);

tool(
  "gd_set_level_settings",
  "Change level settings. Only the fields you send change. Colors are '#rrggbb'.",
  {
    custom_song_id: z.number().int().optional().describe("Newgrounds song ID (0 = none)"),
    official_song: z.number().int().optional().describe("Official song index (0 = Stereo Madness, 1 = Back on Track...)"),
    song_offset: z.number().optional(),
    start_mode: z.enum(["cube", "ship", "ball", "ufo", "wave", "robot", "spider", "swing"]).optional(),
    start_speed: z.enum(["slow", "normal", "fast", "faster", "fastest"]).optional(),
    start_mini: z.boolean().optional(),
    start_dual: z.boolean().optional(),
    flip_gravity: z.boolean().optional(),
    platformer: z.boolean().optional(),
    background: z.number().int().optional().describe("Background texture number (1-59)"),
    ground: z.number().int().optional().describe("Ground texture number (1-22)"),
    ground_line: z.number().int().optional().describe("Ground line style (1-3)"),
    middleground: z.number().int().optional().describe("Middleground texture (0 = none)"),
    colors: z
      .record(z.string(), z.string())
      .optional()
      .describe("e.g. {\"background\": \"#287dff\", \"ground\": \"#0066ff\", \"line\": \"#ffffff\"}; also color channel numbers \"1\"-\"999\""),
  },
  (a) => callLive("POST", "/level-settings", a),
);

await server.connect(new StdioServerTransport());
