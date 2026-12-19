/**
 * The engine's stateless bursts (g2t/anim/burst.hpp, `anim::burst_spark`),
 * for the tools: where each particle of a burst is follows from the time
 * since the burst and its seed, nothing simulated. Only the flat star of the
 * interface (C37's sparks around the score and the stars): the engine's
 * `BurstShape::Ring` with `normal` towards the screen, so that a burst tried
 * in the gallery is the same burst in the game (same hash, same numbers:
 * `{ count, speed, drag, lifetime, size, jitter, gravity, emit, lifeJitter,
 * startOut, swell, birth, death }` are `BurstSettings`' members, `gravity`
 * along y only). Lengths are whatever the caller uses (points here).
 *
 * Also core/random.hpp's `mix64` on 64-bit BigInts: the same seeds as the game.
 */

const MASK = (1n << 64n) - 1n;

/** core/random.hpp's mix64 (splitmix64's finaliser); with `value`, mix64(x ^ mix64(value)). BigInts. */
export function mix64(x, value) {
  if (value !== undefined) return mix64(x ^ mix64(value));
  x = (x + 0x9e3779b97f4a7c15n) & MASK;
  x = ((x ^ (x >> 30n)) * 0xbf58476d1ce4e5b9n) & MASK;
  x = ((x ^ (x >> 27n)) * 0x94d049bb133111ebn) & MASK;
  return x ^ (x >> 31n);
}

// 16 bits of a hash as a number in [-1, 1), or in [0, 1) (burst.hpp's detail::signed_unit, unit).
const signedUnit = (bits) => Number(bits & 0xffffn) / 32768 - 1;
const unit = (bits) => Number(bits & 0xffffn) / 65536;

/** How far a spark thrown at `speed` with `drag` has gone after `time` (anim::burst_distance). */
export const burstDistance = (speed, drag, time) => (drag <= 0 ? speed * time : (speed * (1 - Math.exp(-drag * time))) / drag);

/** How far a steady pull of 1 has moved a particle with `drag` after `time`, from rest (anim::burst_fall). */
export const burstFall = (drag, time) => (drag <= 0 ? 0.5 * time * time : (time - (1 - Math.exp(-drag * time)) / drag) / drag);

/** How long a burst shows anything (anim::burst_duration). */
export const burstDuration = ({ emit = 0, lifetime = 0.35 }) => emit + lifetime;

/**
 * Particle `index` of a flat burst `since` seconds old: { x, y (from the
 * burst's origin), size, life (0 to 1) }, or null before its birth, past
 * its life or past the burst's count. `seed`: a number or a BigInt.
 */
export function burstSpark(burst, seed, index, since) {
  const {
    count = 8, speed = 40, drag = 9, lifetime = 0.35, size = 1, jitter = 0.35, gravity = 0,
    emit = 0, lifeJitter = 0, startOut = 0, swell = 0, birth = 1, death = 0,
  } = burst;
  if (index >= count || lifetime <= 0) return null;
  const hash = mix64(BigInt(seed), BigInt(index));
  const more = mix64(hash);
  const born = (emit * index) / count;
  const lives = lifetime * (1 - lifeJitter * unit(more));
  const age = since - born;
  if (age < 0 || age >= lives) return null;
  const v = speed * (1 + 0.5 * jitter * signedUnit(hash >> 16n));
  const angle = ((2 * Math.PI) / count) * (index + 0.5 * jitter * signedUnit(hash));
  const life = age / lives;
  // Its size: swelling from `birth` (quad out), then on to `death`.
  let scale;
  if (life < swell) {
    const t = life / swell;
    scale = birth + (1 - birth) * t * (2 - t);
  } else {
    const t = swell < 1 ? (life - swell) / (1 - swell) : 1;
    scale = 1 + (death - 1) * t * t;
  }
  const out = startOut * unit(more >> 48n) + burstDistance(v, drag, age);
  return { x: Math.cos(angle) * out, y: Math.sin(angle) * out + gravity * burstFall(drag, age), size: size * scale, life };
}
