// Run `node update.mjs` after changing a file. It copies shared/clover_output.h
// into the headers that use it, so that each library stays a single file that
// people can copy. Then it writes the checksum of every library file into
// libraries.json, for programs that download them, such as Clover Notebook.
// `node update.mjs --check` only tells whether everything is up to date.
import { createHash } from "node:crypto";
import { existsSync, readFileSync, writeFileSync } from "node:fs";

const at = (path) => new URL(path, import.meta.url);
// Windows can check files out with other line endings.
const read = (path) => readFileSync(at(path), "utf8").replaceAll("\r\n", "\n");
const hash = (text) => createHash("sha256").update(text).digest("hex");
const checking = process.argv.includes("--check");

function update(path, text) {
  if (existsSync(at(path)) && read(path) === text) return;
  if (checking)
    throw Error(`${path} is out of date. Run node update.mjs and commit it.`);
  writeFileSync(at(path), text);
}

const libraries = {
  plot: ["plot.h"],
  picture: ["picture.h"],
  sound: ["sound.h"],
  stats: ["stats.h"],
  soundfont: ["soundfont.h", "soundfont.c"],
  microui_raylib: ["microui_raylib.h"],
};
const start = "/* ---- shared/clover_output.h: change it there, not here ---- */\n";
const end = "/* ---- end of shared/clover_output.h ---- */\n";
const shared = start + read("shared/clover_output.h") + end;

const list = {};
for (const [folder, files] of Object.entries(libraries)) {
  list[folder] = { files: {} };
  for (const file of files) {
    const path = `${folder}/${file}`;
    let text = read(path);
    const from = text.indexOf(start),
      to = text.indexOf(end);
    if (from >= 0 && to > from) {
      text = text.slice(0, from) + shared + text.slice(to + end.length);
      update(path, text);
    }
    list[folder].files[file] = hash(text);
  }
}
const json = JSON.stringify(list, null, 2) + "\n";
update("libraries.json", json);
console.log("libraries.json: " + hash(json));
