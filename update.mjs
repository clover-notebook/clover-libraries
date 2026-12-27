// Run `node update.mjs` after changing a file. It copies shared/clover_output.h
// into the headers that use it, and the styles and scripts of the web page into
// the header that writes them, so that each library stays a single file that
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
  plot: ["plot.h", "chart.js"],
  picture: ["picture.h"],
  sound: ["sound.h"],
  stats: ["stats.h"],
  soundfont: ["soundfont.h", "soundfont.c"],
  microui_raylib: ["microui_raylib.h"],
};
const markers = (what) => [
  `/* ---- ${what}, not here ---- */\n`,
  `/* ---- end of ${what.split(":")[0]} ---- */\n`,
];
// Replaces what is between two markers, in files that have them.
function fill(text, [start, end], content) {
  const from = text.indexOf(start),
    to = text.indexOf(end);
  if (from < 0 || to < from) return text;
  return text.slice(0, from + start.length) + content + text.slice(to);
}

// Turns a script or style into a C function that writes it. C89 allows strings
// of 509 characters, so it is a list of short ones.
function embed(name, text) {
  const lines = text
    .replace(/^ *\/\*.*?\*\/\n/gms, "")
    .split("\n")
    .map((line) => line.trim())
    .filter((line) => line && !line.startsWith("//"));
  if (/[^ -~]/.test(lines.join("")))
    throw Error(`${name} has other than ASCII`);
  const short = [];
  for (const line of lines) {
    // ?? can start a trigraph.
    const next = line
      .replaceAll("\\", "\\\\")
      .replaceAll('"', '\\"')
      .replaceAll("??", "?\\?");
    const last = short.at(-1);
    if (last && last.length + next.length < 90)
      short[short.length - 1] += " " + next;
    else short.push(next);
  }
  return (
    `CLOVER_FUNCTION void ${name}(FILE *file) {\n` +
    "    static const char *const lines[] = {\n" +
    short.map((line) => `        "${line}",\n`).join("") +
    "        NULL};\n    clover_write_lines(file, lines);\n}\n"
  );
}
// Several modules become one script. Only what the page needs is global.
const script = (...files) =>
  files
    .map(read)
    .join("")
    .replace(/^import .*\n/gm, "")
    .replace(/^export /gm, "");

const page = fill(
  read("shared/clover_output.h"),
  markers("shared/page.css and page.js: change them there"),
  embed("clover_write_page_style", read("shared/page.css")) +
    embed("clover_write_page_script", script("shared/page.js")),
);
update("shared/clover_output.h", page);
const shared = markers("shared/clover_output.h: change it there");
const charts = markers(
  "plot/page.css, chart.js and page.js: change them there",
);
const chartCode =
  embed("clover_write_plot_style", read("plot/page.css")) +
  embed(
    "clover_write_plot_script",
    "const cloverChart = (() => {\n" +
      script("plot/chart.js", "plot/page.js") +
      "return cloverChart;\n})();\n",
  );

const list = {};
for (const [folder, files] of Object.entries(libraries)) {
  list[folder] = { files: {} };
  for (const file of files) {
    const path = `${folder}/${file}`;
    let text = read(path);
    text = fill(fill(text, shared, page), charts, chartCode);
    update(path, text);
    list[folder].files[file] = hash(text);
  }
}
const json = JSON.stringify(list, null, 2) + "\n";
update("libraries.json", json);
console.log("libraries.json: " + hash(json));
