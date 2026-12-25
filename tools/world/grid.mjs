/**
 * The segments' grid notation (docs/chantiers/C07-monde.md, A3 and B1):
 * reading a grid written in a lot, the automatic variants (mirror, shift)
 * and what tells two segments apart.
 *
 * A grid is written as the player sees it: the plane comes from the bottom.
 * Each line is the gap after the row under it, in seconds, then the three
 * lanes (left G, middle C, right D), a cell each; text after « ← » is a
 * note. The bottom row's gap is from the segment's start.
 *
 *     +1.4  ## ## ..   ← slalom : à droite
 *     +0.9  .. ## ##   ← à gauche
 *
 * The game checks everything when it reads segments.json (game/world,
 * SegmentLibrary): only the shape of a grid is checked here, so that an
 * error says the lot and the segment.
 */

const SURFACES = ".=/123#";
// A roof is written `==`, a ramp `//`: the second character repeats the
// surface, nothing stands there.
const THINGS = ".AWHhGPsS#=/<>[]";
const EXTRAS = "o*";

/** One cell: two characters (surface, object), maybe a third (C11). */
export function checkCell(cell) {
  const ok =
    (cell.length === 2 || cell.length === 3) &&
    SURFACES.includes(cell[0]) &&
    THINGS.includes(cell[1]) &&
    (cell[1] !== "#" || cell[0] === "#") &&
    (cell[0] !== "#" || cell[1] === "#") &&
    (!"=/".includes(cell[1]) || cell[1] === cell[0]) &&
    (cell.length === 2 || EXTRAS.includes(cell[2]));
  if (!ok) throw new Error(`bad cell "${cell}"`);
  return cell;
}

/**
 * The rows of a grid, from the plane on (the bottom line first):
 * [{ gap, cells: [G, C, D], note }].
 */
export function parseGrid(text) {
  const lines = text
    .split("\n")
    .map((line) => line.trim())
    .filter((line) => line.length > 0);
  if (lines.length === 0) throw new Error("empty grid");
  return lines.reverse().map((line) => {
    const [code, note = ""] = line.split("←").map((s) => s.trim());
    const words = code.split(/\s+/);
    if (words.length !== 4) throw new Error(`a row is a gap and three cells: "${line}"`);
    const [gapText, ...cells] = words;
    const gap = Number(gapText.replace(/^\+/, ""));
    if (!Number.isFinite(gap) || gap < 0) throw new Error(`bad gap "${gapText}" in "${line}"`);
    return { gap, cells: cells.map(checkCell), note };
  });
}

/** The grid of rows, written back as in a lot (for messages and tests). */
export function formatGrid(rows) {
  return [...rows]
    .reverse()
    .map((row) => `+${row.gap.toFixed(2).replace(/0$/, "")}  ${row.cells.join(" ")}`)
    .join("\n");
}

const empty = (cell) => cell === "..";

/** Left and right swapped (variant "mirror"). */
export const mirror = (rows) => rows.map((row) => ({
  ...row,
  cells: [...row.cells].reverse().map((cell) =>
    cell.replace(/[<>[\]]/, (arrow) => ({ "<": ">", ">": "<", "[": "]", "]": "[" })[arrow])),
}));

/**
 * Moved one lane towards `side` ("left" or "right") when the lane on that
 * side is empty in every row (variant "shift"): null when it is not.
 */
export function shift(rows, side) {
  const lane = side === "left" ? 0 : 2;
  // A slide also occupies its departure lane, though written at its destination.
  const inward = lane === 0 ? ">]" : "<[";
  if (!rows.every((row) => empty(row.cells[lane]) && !inward.includes(row.cells[1][1]))) return null;
  return rows.map((row) => {
    const [g, c, d] = row.cells;
    return { ...row, cells: side === "left" ? [c, d, ".."] : ["..", g, c] };
  });
}

/** Two grids with the same signature are the same segment. */
export const signature = (rows) => rows.map((row) => `${row.gap}:${row.cells.join(",")}`).join("|");
