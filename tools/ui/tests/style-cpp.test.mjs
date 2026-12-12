// The charter exists twice: here for the tools (style.mjs, its source) and
// in the game (game/view/include/g2t/view/ui_style.hpp, kUiStyle). This
// test reads the C++ initializer and fails as soon as the two differ.
import { expect, test } from "bun:test";
import { readFileSync } from "node:fs";
import { UI_STYLE } from "../style.mjs";

const header = readFileSync(
  new URL("../../../game/view/include/g2t/view/ui_style.hpp", import.meta.url),
  "utf8",
);

/**
 * The value of a C++ designated initializer, as the charter writes it:
 * `{.member = …}` an object (snake_case keys back to camelCase), `{a, b}` an
 * array, 0xRRGGBB a "#RRGGBB" colour, 1.5f a number.
 */
function parseInitializer(source) {
  const tokens = source.match(/"[^"]*"|\.[a-z_]+|0x[0-9A-Fa-f]+|-?[0-9][0-9.]*f?|true|false|[{},=]/g);
  let at = 0;
  const next = () => tokens[at++];
  const expectToken = (token) => {
    if (next() !== token) throw new Error(`expected ${token} near token ${at}`);
  };
  const camel = (name) => name.replace(/_([a-z])/g, (_, c) => c.toUpperCase());
  const value = () => {
    const token = next();
    if (token === "{") return tokens[at].startsWith(".") ? object() : array();
    if (token.startsWith('"')) return token.slice(1, -1);
    if (token.startsWith("0x")) return `#${token.slice(2).toUpperCase().padStart(6, "0")}`;
    if (token === "true" || token === "false") return token === "true";
    return Number(token.replace(/f$/, ""));
  };
  const object = () => {
    const result = {};
    while (tokens[at] !== "}") {
      const key = camel(next().slice(1));
      expectToken("=");
      result[key] = value();
      if (tokens[at] === ",") next();
    }
    next();
    return result;
  };
  const array = () => {
    const result = [];
    while (tokens[at] !== "}") {
      result.push(value());
      if (tokens[at] === ",") next();
    }
    next();
    return result;
  };
  return value();
}

const initializer = header.match(/inline constexpr UiStyle kUiStyle(\{[\s\S]*?\n\});/);

test("ui_style.hpp holds the charter's initializer", () => {
  expect(initializer).not.toBeNull();
});

test("kUiStyle is UI_STYLE, member for member", () => {
  expect(parseInitializer(initializer[1])).toEqual(UI_STYLE);
});

test("the parser reads what the header writes", () => {
  expect(parseInitializer('{.a_b = 0x0E1A36, .c = {0.0f, 0.06f}, .d = "x y", .e = true, .f = -2.0f}')).toEqual({
    aB: "#0E1A36",
    c: [0, 0.06],
    d: "x y",
    e: true,
    f: -2,
  });
});
