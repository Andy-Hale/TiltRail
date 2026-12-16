// Does the relay accept what the firmware signs? See run.sh.
//   node check.mjs <relay/src/index.js> <the harness's output> <the simulator's request> <the text the simulator signed>
import fs from "node:fs";
import assert from "node:assert/strict";
const [relayPath, keyFile, bodyFile, signedFile] = process.argv.slice(2);
const R = await import(fs.realpathSync(relayPath));
const key = JSON.parse(fs.readFileSync(keyFile, "utf8"));
const signed = fs.readFileSync(signedFile, "utf8");
const b64 = (h) => Buffer.from(h, "hex").toString("base64");

// 1. the request the firmware built (in the simulator): the relay accepts its shape, and rebuilds the same text
const body = JSON.parse(fs.readFileSync(bodyFile, "utf8"));
const asSent = R.parseSubmission(JSON.stringify(body));
assert.equal(R.messageOf(asSent), signed, "the relay rebuilds the text the firmware signed");
console.log("ok  the relay reads the firmware's request and rebuilds the signed text:\n    " + signed);

// 2. the same request with a key and a signature from the firmware's real signing code
body.pub = b64(key.pub); body.sig = b64(key.sig);
let file = null;
globalThis.fetch = async (url, init = {}) => {
  if ((init.method || "GET") === "GET") return file === null ? new Response("{}", { status: 404 }) : new Response(JSON.stringify({ sha: "s", content: btoa(file) }));
  file = atob(JSON.parse(init.body).content); return new Response("{}");
};
const post = async (b) => {
  const r = await R.default.fetch(new Request("https://relay.test/v1/score", { method: "POST", body: JSON.stringify(b) }), { GITHUB_TOKEN: "t" }, {});
  return { status: r.status, text: (await r.text()).trim() };
};
let r = await post(body);
assert.equal(r.status, 200, "the relay accepts the firmware's signature: " + r.text);
assert.ok(file.includes(`"dev":"${key.dev}"`), "the relay and the firmware agree on the device's id");
console.log("ok  the relay accepts the signature, and both sides get the same device id " + key.dev);
console.log("    " + r.text.replace(/\n/g, "\n    "));

// 3. a changed score must be refused
const bad = JSON.parse(JSON.stringify(body)); bad.scores[0][2] += 1;
r = await post(bad);
assert.equal(r.status, 403, "a changed score is refused");
console.log("ok  a changed score is refused: " + r.text);
