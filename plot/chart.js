// Draws a chart on a canvas and tells what is under the pointer. Clover
// Notebook and the web page that plot.h saves both use this file, so a chart
// looks the same everywhere. `node update.mjs` copies it into plot.h.
//
// It works in CSS pixels. The caller scales the canvas for the screen or for a
// file, and gives the colors: edge, line, muted, soft, fg, cell, pick, accent.
//
// A chart has a kind, and can have a title and names for its axes, x and y:
// lines      series: [{ name, points: [[x, y], …] }, …]
// bars       labels: […], series: [{ name, values: [number or null, …] }, …]
// histogram  bins: number, if chosen, series: [{ name, values: […] }, …]
// heatmap    name, columns, values: [number or null, …], row by row

export const seriesColors = [
  "#5bdeb0",
  "#ab94ff",
  "#f9af68",
  "#66bdfa",
  "#f57fa2",
  "#e6d764",
  "#6cdfeb",
  "#fd886d",
];
export const seriesColor = (index) => seriesColors[index % seriesColors.length];

export function rangeOf(values) {
  let from = Infinity,
    to = -Infinity;
  for (const value of values) {
    if (value < from) from = value;
    if (value > to) to = value;
  }
  if (from > to) return [0, 1];
  return from === to ? [from - 1, to + 1] : [from, to];
}

export function ticks([from, to], count) {
  // Halves, because the whole range can be more than a number holds
  const raw = ((to / 2 - from / 2) / count) * 2,
    unit = 10 ** Math.floor(Math.log10(raw));
  const step = ([1, 2, 2.5, 5, 10].find((n) => n * unit >= raw) || 10) * unit;
  const values = [];
  for (let i = 0; i < 60; i++) {
    const n = (Math.ceil(from / step - 0.002) + i) * step;
    if (!(n - to <= step * 0.002)) break;
    values.push(n);
  }
  return values;
}

// A number with 4 digits. A long one, such as 1e+12, has no room for its zeros.
export function pretty(n) {
  const short = Number(n.toPrecision(4));
  return Math.abs(short) < 1e7 ? String(short) : short.toExponential();
}

// Shared bins for every series, so their counts can be compared. Without a
// chosen count, round limits near the square root of the sample size are used.
export function histogram(series, count) {
  const values = series.flatMap((s) => s.values);
  if (!values.length) return [];
  const range = rangeOf(values);
  let edges;
  if (!count) {
    const longest = Math.max(...series.map((s) => s.values.length));
    edges = ticks(range, Math.min(40, Math.max(5, Math.sqrt(longest))));
    // Numbers that hardly differ have no round limits between them.
    if (edges.length < 2 || edges[0] === edges[1]) count = 10;
  }
  if (count) {
    edges = Array.from(
      { length: count + 1 },
      (_, i) => range[0] * (1 - i / count) + range[1] * (i / count),
    );
  } else {
    const step = edges[1] - edges[0];
    const largest = Number.MAX_VALUE;
    if (edges[0] > range[0]) edges.unshift(Math.max(-largest, edges[0] - step));
    if (edges[edges.length - 1] < range[1])
      edges.push(Math.min(largest, edges[edges.length - 1] + step));
  }
  const bins = edges.slice(0, -1).map((from, i) => ({
    from,
    to: edges[i + 1],
    counts: series.map(() => 0),
  }));
  const last = edges[edges.length - 1];
  const half = last / 2 - edges[0] / 2;
  series.forEach((s, index) => {
    for (const value of s.values) {
      const share = (value / 2 - edges[0] / 2) / half;
      const bin = Math.floor(share * bins.length);
      bins[Math.max(0, Math.min(bin, bins.length - 1))].counts[index]++;
    }
  });
  return bins;
}

// Keeps the longest bar away from the edge of the chart.
const headroom = 1.06;
// Finds the ranges of a chart without the series that are hidden by name.
// `active` has the positions of the others, so colors never move.
export function measure(chart, hidden) {
  if (chart.kind === "heatmap") {
    const rows = chart.values.length / chart.columns;
    return { chart, active: [], x: [0, chart.columns], y: [0, rows], bins: [] };
  }
  const active = chart.series.flatMap((s, i) =>
    hidden.includes(s.name) ? [] : [i],
  );
  if (chart.kind === "lines") {
    const points = active.flatMap((i) => chart.series[i].points);
    return {
      chart,
      active: active.filter((i) => chart.series[i].points.length),
      x: rangeOf(points.map((p) => p[0])),
      y: rangeOf(points.map((p) => p[1])),
      bins: [],
    };
  }
  if (chart.kind === "bars") {
    const values = active.flatMap((i) => chart.series[i].values);
    const heights = values.filter((n) => n !== null);
    // Bars compare lengths, so they always start at zero.
    const y = rangeOf([0, ...heights]);
    if (heights.every((n) => n === 0)) y[0] = 0;
    return {
      chart,
      active,
      x: [0, chart.labels.length],
      y: [y[0] * headroom, y[1] * headroom],
      bins: [],
    };
  }
  const bins = histogram(
    active.map((i) => chart.series[i]),
    chart.bins,
  );
  return {
    chart,
    active,
    x: bins.length ? [bins[0].from, bins[bins.length - 1].to] : [0, 1],
    y: [0, Math.max(1, ...bins.flatMap((bin) => bin.counts)) * headroom],
    bins,
  };
}

function frame({ chart, x, y }, { width, height }) {
  const left = 44 + (chart.y ? 20 : 0),
    right = width - (chart.kind === "heatmap" ? 66 : 22),
    top = 14 + (chart.title ? 22 : 0),
    bottom = height - 29 - (chart.x ? 18 : 0);
  // The first row of a heatmap is at the top, like a table.
  const down = chart.kind === "heatmap" ? y : [y[1], y[0]];
  const share = (n, [from, to]) => (n / 2 - from / 2) / (to / 2 - from / 2);
  const value = (part, [from, to]) => from * (1 - part) + to * part;
  return {
    left,
    right,
    top,
    bottom,
    toX: (n) => left + share(n, x) * (right - left),
    toY: (n) => top + share(n, down) * (bottom - top),
    fromX: (n) => value((n - left) / (right - left), x),
    fromY: (n) => value((n - top) / (bottom - top), down),
  };
}

// Mixes two colors such as #0ae2a2.
function mix(from, to, amount) {
  const part = (color, i) => parseInt(color.slice(i, i + 2), 16);
  const parts = [1, 3, 5].map((i) => {
    const n = part(from, i) + (part(to, i) - part(from, i)) * amount;
    return Math.round(n).toString(16).padStart(2, "0");
  });
  return "#" + parts.join("");
}

// Negative values get a second color, with the background at zero.
function heatScale(values, colors) {
  const [low, high] = rangeOf(values.filter((n) => n !== null));
  const strong = colors.accent;
  if (low < 0 && high > 0) {
    const limit = Math.max(-low, high);
    return {
      range: [-limit, limit],
      color: (n) =>
        mix(colors.edge, n < 0 ? "#fd886d" : strong, Math.abs(n) / limit),
    };
  }
  return {
    range: [low, high],
    color: (n) =>
      mix(colors.edge, strong, (n / 2 - low / 2) / (high / 2 - low / 2)),
  };
}

export const english = {
  cell: (row, column) => "row " + row + ", column " + column,
  between: (from, to) => from + " to " + to,
  nothing: "no value",
};
// What is at a place in the chart: a title, a row for each series, the points
// to mark, and the highlighted label, bin or heatmap cell as `slot`.
export function readAt(view, size, pointer, words = english) {
  const { chart, active, bins } = view;
  const at = frame(view, size);
  const shown = (value) => (value === null ? words.nothing : pretty(value));
  if (
    pointer.x < at.left ||
    pointer.x > at.right ||
    pointer.y < 0 ||
    pointer.y > size.height
  )
    return;
  const x = at.fromX(pointer.x);
  if (chart.kind === "heatmap") {
    const rows = chart.values.length / chart.columns;
    const column = Math.min(chart.columns - 1, Math.floor(x)),
      row = Math.max(0, Math.min(rows - 1, Math.floor(at.fromY(pointer.y))));
    const slot = row * chart.columns + column;
    return {
      title: words.cell(row, column),
      rows: [{ name: chart.name, value: shown(chart.values[slot]) }],
      marks: [],
      slot,
    };
  }
  if (!active.length) return;
  if (chart.kind === "lines") {
    const marks = active.map((series) => {
      const [nearestX, y] = chart.series[series].points.reduce((a, b) =>
        Math.abs(a[0] - x) < Math.abs(b[0] - x) ? a : b,
      );
      return { series, x: nearestX, y };
    });
    return {
      title: "x = " + pretty(marks[0].x),
      rows: marks.map(({ series, y }) => ({
        name: chart.series[series].name,
        value: pretty(y),
      })),
      marks,
    };
  }
  if (chart.kind === "bars") {
    const slot = Math.min(chart.labels.length - 1, Math.floor(x));
    return {
      title: chart.labels[slot],
      rows: active.map((series) => {
        const { name, values } = chart.series[series];
        return { name, value: shown(values[slot]) };
      }),
      marks: [],
      slot,
    };
  }
  if (!bins.length) return;
  const width = bins[0].to - bins[0].from;
  const slot = Math.max(
    0,
    Math.min(bins.length - 1, Math.floor((x - bins[0].from) / width)),
  );
  return {
    title: words.between(pretty(bins[slot].from), pretty(bins[slot].to)),
    rows: active.map((series, i) => ({
      name: chart.series[series].name,
      value: String(bins[slot].counts[i]),
    })),
    marks: [],
    slot,
  };
}

function axes(c, view, size, at, colors) {
  const { chart } = view;
  const { width, height } = size;
  c.textAlign = "center";
  const xLabel = (text, x, room) => {
    c.fillStyle = colors.muted;
    c.fillText(text, x, at.bottom + 19, room);
  };
  if (chart.kind === "bars") {
    const room = (at.right - at.left) / chart.labels.length;
    // Leave labels out rather than squeezing them until nobody can read them.
    const step = Math.ceil(26 / room);
    chart.labels.forEach((label, i) => {
      if (i % step === 0)
        xLabel(label, at.toX(i + 0.5), Math.max(12, room * step - 6));
    });
  } else {
    const count = Math.max(2, Math.min(10, Math.floor(width / 82)));
    const whole = chart.kind === "heatmap";
    for (const n of ticks(view.x, count)) {
      if (whole && (!Number.isInteger(n) || n >= view.x[1])) continue;
      const x = Math.round(at.toX(whole ? n + 0.5 : n)) + 0.5;
      if (!whole) {
        c.strokeStyle = colors.edge;
        c.beginPath();
        c.moveTo(x, at.top);
        c.lineTo(x, at.bottom);
        c.stroke();
      }
      xLabel(pretty(n), x, 52);
    }
  }
  c.textAlign = "right";
  for (const n of ticks(view.y, Math.max(4, Math.floor(height / 42)))) {
    const heat = chart.kind === "heatmap";
    if ((heat || chart.kind === "histogram") && !Number.isInteger(n)) continue;
    if (heat && n >= view.y[1]) continue;
    const y = Math.round(at.toY(heat ? n + 0.5 : n)) + 0.5;
    if (!heat) {
      c.strokeStyle =
        n === 0 ? mix(colors.line, colors.muted, 0.3) : colors.edge;
      c.beginPath();
      c.moveTo(at.left, y);
      c.lineTo(at.right, y);
      c.stroke();
    }
    c.fillStyle = colors.muted;
    c.fillText(pretty(n), at.left - 11, y, 32);
  }
}

function titles(c, { chart }, { height }, at, colors) {
  const middle = (at.left + at.right) / 2,
    room = at.right - at.left;
  c.textAlign = "center";
  if (chart.title) {
    c.save();
    c.font = "600 13px Inter, system-ui, sans-serif";
    c.fillStyle = colors.fg;
    c.fillText(chart.title, middle, 14, room);
    c.restore();
  }
  c.fillStyle = colors.soft;
  if (chart.x) c.fillText(chart.x, middle, height - 9, room);
  if (chart.y) {
    c.save();
    c.translate(10, (at.top + at.bottom) / 2);
    c.rotate(-Math.PI / 2);
    c.fillText(chart.y, 0, 0, at.bottom - at.top);
    c.restore();
  }
}

// One group of bars per label or bin, with a small gap between neighbors.
function columns(c, at, active, from, to, heights) {
  const width = (to - from) / active.length,
    gap = width > 6 ? 2 : width > 3 ? 1 : 0,
    zero = at.toY(0);
  heights.forEach((height, i) => {
    if (!height) return;
    const x = from + i * width + gap / 2,
      end = at.toY(height),
      radius = Math.min(4, (width - gap) / 2, Math.abs(end - zero));
    c.fillStyle = seriesColor(active[i]);
    c.beginPath();
    c.roundRect(
      x,
      Math.min(end, zero),
      Math.max(0.5, width - gap),
      Math.abs(end - zero),
      height > 0 ? [radius, radius, 0, 0] : [0, 0, radius, radius],
    );
    c.fill();
  });
}

function heatmap(c, chart, at, slot, colors) {
  const { range, color } = heatScale(chart.values, colors);
  const width = (at.right - at.left) / chart.columns,
    height = ((at.bottom - at.top) * chart.columns) / chart.values.length;
  const gap = Math.min(width, height) > 12 ? 1 : 0;
  const place = (i) => [
    at.left + (i % chart.columns) * width,
    at.top + Math.floor(i / chart.columns) * height,
  ];
  chart.values.forEach((value, i) => {
    if (value === null) return;
    const [x, y] = place(i);
    c.fillStyle = color(value);
    // Small cells overlap slightly, or thin lines would show between them.
    c.fillRect(
      x,
      y,
      width - gap + (gap ? 0 : 0.6),
      height - gap + (gap ? 0 : 0.6),
    );
  });
  if (slot !== undefined) {
    c.strokeStyle = colors.fg;
    c.lineWidth = 1.5;
    c.strokeRect(...place(slot), width - gap, height - gap);
  }
  const scale = c.createLinearGradient(0, at.bottom, 0, at.top);
  for (let i = 0; i <= 8; i++)
    scale.addColorStop(
      i / 8,
      color(range[0] * (1 - i / 8) + range[1] * (i / 8)),
    );
  c.fillStyle = scale;
  c.fillRect(at.right + 12, at.top, 8, at.bottom - at.top);
  c.fillStyle = colors.muted;
  c.textAlign = "left";
  const short = (n) => String(Number(n.toPrecision(3)));
  c.fillText(short(range[1]), at.right + 25, at.top + 5, 38);
  c.fillText(short(range[0]), at.right + 25, at.bottom - 5, 38);
}

export function paint(c, view, size, colors, pointer) {
  const { chart, active, bins } = view;
  const at = frame(view, size);
  const reading = pointer && readAt(view, size, pointer);
  c.font = '11px "JetBrains Mono", ui-monospace, Consolas, Menlo, monospace';
  c.textBaseline = "middle";
  titles(c, view, size, at, colors);
  if (!active.length && chart.kind !== "heatmap") return;
  axes(c, view, size, at, colors);
  const slot = reading ? reading.slot : undefined;
  if (chart.kind === "heatmap") return heatmap(c, chart, at, slot, colors);
  if (chart.kind === "bars" || chart.kind === "histogram") {
    const slots = chart.kind === "bars" ? chart.labels.length : bins.length;
    for (let i = 0; i < slots; i++) {
      const bin = bins[i];
      const from = at.toX(bin ? bin.from : i),
        to = at.toX(bin ? bin.to : i + 1);
      if (i === slot) {
        c.fillStyle = colors.pick;
        c.fillRect(from, at.top, to - from, at.bottom - at.top);
      }
      // Labels are separate things, bins touch each other.
      const margin = bin ? 0 : (to - from) * 0.14;
      columns(
        c,
        at,
        active,
        from + margin,
        to - margin,
        bin ? bin.counts : active.map((s) => chart.series[s].values[i]),
      );
    }
    return;
  }
  if (reading) {
    c.strokeStyle = colors.muted;
    c.setLineDash([3, 3]);
    c.beginPath();
    c.moveTo(pointer.x, at.top);
    c.lineTo(pointer.x, at.bottom);
    c.stroke();
    c.setLineDash([]);
  }
  for (const index of active) {
    const { points } = chart.series[index];
    const color = seriesColor(index);
    c.beginPath();
    c.lineWidth = 2.35;
    c.lineJoin = "round";
    c.lineCap = "round";
    for (const [x, y] of points) c.lineTo(at.toX(x), at.toY(y));
    c.strokeStyle = color;
    c.stroke();
    const mark = reading
      ? reading.marks.find((m) => m.series === index)
      : points.length === 1 && { x: points[0][0], y: points[0][1] };
    if (mark) {
      c.beginPath();
      c.arc(at.toX(mark.x), at.toY(mark.y), 4, 0, Math.PI * 2);
      c.fillStyle = color;
      c.fill();
      c.strokeStyle = colors.cell;
      c.stroke();
    }
  }
}
