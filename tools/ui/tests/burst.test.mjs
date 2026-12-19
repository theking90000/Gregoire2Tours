// The tools' flat bursts follow the engine's anim::burst_spark (C37).
import { expect, test } from "bun:test";
import { burstDistance, burstDuration, burstFall, burstSpark, mix64 } from "../burst.mjs";

test("mix64 is splitmix64's, as core/random.hpp", () => {
  expect(mix64(0n)).toBe(0xe220a8397b1dcdafn); // splitmix64's first number from 0
  expect(mix64(5n, 7n)).toBe(mix64(5n ^ mix64(7n)));
});

test("a burst is the same at any instant asked, and nothing outside its life", () => {
  const burst = { count: 8, speed: 200, drag: 6, lifetime: 0.5, size: 10, jitter: 0.4, lifeJitter: 0.2 };
  expect(burstSpark(burst, 3, 2, 0.2)).toEqual(burstSpark(burst, 3n, 2, 0.2));
  expect(burstSpark(burst, 3, 8, 0.1)).toBeNull(); // past the count
  expect(burstSpark(burst, 3, 0, -0.01)).toBeNull(); // before its birth
  expect(burstSpark(burst, 3, 0, 0.5)).toBeNull(); // past its life
  expect(burstSpark(burst, 4, 0, 0.2)).not.toEqual(burstSpark(burst, 3, 0, 0.2)); // another seed
  expect(burstDuration(burst)).toBe(0.5);
});

test("the sparks fly out all around, slowing down, and fall with the gravity", () => {
  const burst = { count: 12, speed: 100, drag: 5, lifetime: 1, jitter: 0 };
  const at = (i, t) => burstSpark(burst, 1, i, t);
  for (let i = 0; i < 12; i++) {
    const s = at(i, 0.3);
    expect(Math.hypot(s.x, s.y)).toBeCloseTo(burstDistance(100, 5, 0.3), 4);
    expect(Math.atan2(s.y, s.x)).toBeCloseTo(Math.atan2(Math.sin((i * Math.PI) / 6), Math.cos((i * Math.PI) / 6)), 4);
  }
  expect(burstDistance(100, 5, 0.6) - burstDistance(100, 5, 0.3)).toBeLessThan(burstDistance(100, 5, 0.3));
  const falling = burstSpark({ ...burst, gravity: 50 }, 1, 0, 0.3);
  expect(falling.y - at(0, 0.3).y).toBeCloseTo(50 * burstFall(5, 0.3), 6);
});

test("its size swells from `birth`, then goes to `death`", () => {
  const burst = { count: 1, lifetime: 1, size: 10, swell: 0.2, birth: 0.5, death: 0 };
  expect(burstSpark(burst, 1, 0, 0).size).toBeCloseTo(5, 6);
  expect(burstSpark(burst, 1, 0, 0.2).size).toBeCloseTo(10, 6);
  expect(burstSpark(burst, 1, 0, 0.999).size).toBeLessThan(0.1);
});
