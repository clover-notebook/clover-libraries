// Opens the expected pages in Chrome and checks that every chart, picture and
// sound is there with its buttons. CHROME is the browser, if it isn't found.
import { execFileSync } from "node:child_process";
import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";

const chrome = process.env.CHROME || "google-chrome";
const count = (text, part) => text.split(part).length - 1;

for (const path of [
  "plot/test-page.html",
  "picture/test-page.html",
  "sound/test-page.html",
  "tests/two-files.html",
]) {
  const url = new URL("../" + path, import.meta.url);
  const saved = readFileSync(url, "utf8");
  const shown = execFileSync(
    chrome,
    ["--headless", "--no-sandbox", "--dump-dom", url.href],
    {
      encoding: "utf8",
      maxBuffer: 1 << 28,
      stdio: ["ignore", "pipe", "ignore"],
    },
  );
  const charts = count(saved, "cloverChart(document.currentScript,");
  const media = count(saved, "cloverPage.media(document.currentScript,");
  // A chart whose script failed has no canvas, or one that was never drawn,
  // which is 300 pixels wide.
  const drawn = [...shown.matchAll(/<canvas[^>]* width="(\d+)"/g)];
  const wrong =
    charts + media === 0 ||
    drawn.filter(([, width]) => width !== "300").length !== charts ||
    count(shown, 'aria-label="Expand plot"') !== charts ||
    count(shown, 'aria-label="Download ') !== charts + media;
  if (wrong) throw Error(`${fileURLToPath(url)} is not shown completely.`);
  console.log(`OK ${path}: ${charts} charts, ${media} pictures and sounds`);
}
