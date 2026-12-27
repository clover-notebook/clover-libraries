// Shows a chart on the page that a program saves, with the same buttons as in
// Clover Notebook. chart.js draws it.
import { measure, paint, readAt, seriesColor } from "./chart.js";

function element(type, className, ...children) {
  const node = document.createElement(type);
  if (className) node.className = className;
  node.append(...children);
  return node;
}

function describe(chart) {
  const kinds = {
    lines: "Line plot",
    bars: "Bar chart",
    histogram: "Histogram",
    heatmap: "Heatmap",
  };
  const names = chart.series ? chart.series.map((s) => s.name) : [chart.name];
  const title = chart.title ? chart.title + ". " : "";
  return title + kinds[chart.kind] + " of " + names.join(", ");
}

function palette() {
  const style = getComputedStyle(document.documentElement);
  const names = "edge line muted soft fg cell pick accent".split(" ");
  return Object.fromEntries(
    names.map((name) => [name, style.getPropertyValue("--" + name).trim()]),
  );
}

function show(plot, chart, large) {
  const canvas = element("canvas"),
    legend = element("div", "legend"),
    header = element("div", "plot-header", legend),
    probe = element("div", "probe");
  let hidden = [],
    view,
    pointer;
  canvas.setAttribute("role", "img");
  canvas.setAttribute("aria-label", describe(chart));

  const size = () => ({
    width: canvas.clientWidth,
    height: canvas.clientHeight,
  });
  function draw(target, scale, at) {
    const { width, height } = size();
    target.width = width * scale;
    target.height = height * scale;
    const c = target.getContext("2d");
    c.scale(scale, scale);
    paint(c, view, { width, height }, palette(), at);
    return c;
  }
  function refresh() {
    draw(canvas, devicePixelRatio || 1, pointer);
    const reading = pointer && readAt(view, size(), pointer);
    probe.hidden = !reading;
    if (!reading) return;
    const rows = reading.rows.map((row) =>
      element("div", "", row.name + "  " + row.value),
    );
    probe.replaceChildren(reading.title, ...rows);
    // Beside the pointer, on the side with more room
    const { width } = size(),
      x = pointer.x + canvas.offsetLeft,
      left = pointer.x <= width / 2;
    probe.style.left = left ? x + 14 + "px" : "";
    probe.style.right = left ? "" : plot.clientWidth - x + 14 + "px";
  }
  function hide(names) {
    hidden = names;
    view = measure(chart, hidden);
    const items = (chart.series || []).map(({ name }, i) => {
      const dot = element("i"),
        off = hidden.includes(name);
      dot.style.background = seriesColor(i);
      const button = element("button", off ? "off" : "", dot, name);
      button.title = "Toggle " + name;
      button.setAttribute("aria-pressed", String(!off));
      button.onclick = () => {
        hide(off ? hidden.filter((n) => n !== name) : [...hidden, name]);
        legend.children[i].focus();
      };
      return button;
    });
    if (!chart.series) items.push(element("span", "", chart.name));
    if (hidden.length)
      items.push(cloverPage.button("reset", "Reset series", () => hide([])));
    legend.replaceChildren(...items);
    if (canvas.clientWidth) refresh();
  }

  header.append(
    cloverPage.button("save", "Download plot as PNG", () => {
      const file = element("canvas"),
        c = draw(file, 2);
      c.globalCompositeOperation = "destination-over";
      c.fillStyle = palette().cell;
      c.fillRect(0, 0, file.width, file.height);
      file.toBlob((blob) => cloverPage.save(blob, "plot.png"));
    }),
  );
  if (!large)
    header.append(
      cloverPage.button("expand", "Expand plot", () => expand(chart)),
    );
  canvas.onpointermove = (event) => {
    pointer = { x: event.offsetX, y: event.offsetY };
    refresh();
  };
  canvas.onpointerleave = () => {
    pointer = undefined;
    refresh();
  };
  probe.hidden = true;
  plot.classList.add("plot");
  plot.append(header, canvas, probe);
  hide([]);
  const observer = new ResizeObserver(() => canvas.clientWidth && refresh());
  observer.observe(canvas);
  // The colors follow the computer.
  matchMedia("(prefers-color-scheme: dark)").addEventListener(
    "change",
    () => canvas.isConnected && refresh(),
  );
}

function expand(chart) {
  const plot = element("div"),
    close = cloverPage.button("close", "Close", () => dialog.close()),
    title = element("h2", "", chart.title || "Plot"),
    dialog = element("dialog", "", element("header", "", title, close), plot);
  dialog.setAttribute("aria-label", chart.title || "Plot");
  dialog.onclose = () => dialog.remove();
  dialog.onclick = (event) => event.target === dialog && dialog.close();
  document.body.append(dialog);
  dialog.showModal();
  show(plot, chart, true);
}

// The script that has the data is inside the figure of its chart.
export function cloverChart(script, chart) {
  const figure = script.parentElement;
  script.remove();
  show(figure, chart, false);
}
