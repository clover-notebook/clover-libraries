// Run with node --test
import assert from "node:assert/strict";
import { test } from "node:test";
import { histogram, measure, pretty, rangeOf, readAt, ticks } from "./chart.js";

test("ticks are round numbers, also for the largest range", () => {
  assert.deepEqual(ticks([0, 1], 5), [0, 0.2, 0.4, 0.6000000000000001, 0.8, 1]);
  assert.deepEqual(ticks([-1, 1], 4), [-1, -0.5, 0, 0.5, 1]);
  const all = [-Number.MAX_VALUE, Number.MAX_VALUE];
  assert.deepEqual(ticks(all, 5), [-1e308, 0, 1e308]);
  assert.deepEqual(rangeOf([]), [0, 1]);
  assert.deepEqual(rangeOf([3]), [2, 4]);
});

test("numbers are short", () => {
  const numbers = [0, -20, 1234.56, 0.5, 123456, 1e12, -1.23456e300, 2.5e-9];
  assert.equal(
    numbers.map(pretty).join(" "),
    "0 -20 1235 0.5 123500 1e+12 -1.235e+300 2.5e-9",
  );
});

test("a histogram counts every value once", () => {
  for (const values of [
    [1, 2, 2, 3],
    [5],
    [1e15, 1e15 + 0.125],
    [-Number.MAX_VALUE, 0, Number.MAX_VALUE],
  ])
    for (const count of [undefined, 1, 7]) {
      const bins = histogram([{ name: "A", values }], count);
      if (count) assert.equal(bins.length, count);
      const counted = bins.reduce((sum, bin) => sum + bin.counts[0], 0);
      assert.equal(counted, values.length);
    }
});

test("the pointer finds values, and hidden series are left out", () => {
  const chart = {
    kind: "bars",
    labels: ["Paris", "Oslo"],
    series: [
      { name: "January", values: [5, -3] },
      { name: "July", values: [20, null] },
    ],
  };
  const size = { width: 800, height: 240 };
  const reading = readAt(measure(chart, []), size, { x: 700, y: 100 });
  assert.equal(reading.title, "Oslo");
  assert.deepEqual(reading.rows, [
    { name: "January", value: "-3" },
    { name: "July", value: "no value" },
  ]);
  const view = measure(chart, ["July"]);
  assert.deepEqual(view.active, [0]);
  assert.equal(view.y[1], 5 * 1.06);
});
