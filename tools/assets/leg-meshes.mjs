// C53. Cut along existing rings of the two masters in their native glTF coordinates.
// The two pieces share the rim at rest. Rounded ends overlap when the joint bends.
function cap(mesh, rim, height) {
  const { positions, normals, colors, indices, locked } = mesh;
  const average = (values, k) => rim.reduce((sum, i) => sum + values[3 * i + k], 0) / rim.length;
  const centre = [0, 1, 2].map((k) => average(positions, k));
  const angle = (i) => Math.atan2(positions[3 * i + 2] - centre[2], positions[3 * i] - centre[0]);
  rim.sort((i, j) => angle(i) - angle(j));
  if (height > 0) rim.reverse();
  for (const i of rim) locked[i] = 1;

  let prev = rim;
  for (const a of [Math.PI / 8, Math.PI / 4, 3 * Math.PI / 8]) {
    const ring = rim.map((i) => {
      const normal = [];
      for (let k = 0; k < 3; k++) {
        const j = 3 * i + k;
        const rise = k === 1 ? Math.sin(a) : 0;
        positions.push(centre[k] + (positions[j] - centre[k]) * Math.cos(a) + height * rise);
        normal.push(normals[j] * Math.cos(a) + Math.sign(height) * rise);
        colors.push(colors[j]);
      }
      const length = Math.hypot(...normal);
      normals.push(...normal.map((v) => v / length));
      return locked.push(0) - 1;
    });
    for (let i = 0; i < rim.length; i++) {
      const j = (i + 1) % rim.length;
      indices.push(prev[i], prev[j], ring[i], ring[i], prev[j], ring[j]);
    }
    prev = ring;
  }
  const pole = locked.push(0) - 1;
  positions.push(centre[0], centre[1] + height, centre[2]);
  normals.push(0, Math.sign(height), 0);
  colors.push(...[0, 1, 2].map((k) => average(colors, k)));
  for (let i = 0; i < prev.length; i++) indices.push(prev[i], prev[(i + 1) % prev.length], pole);
}

function cut(mesh, lower, distance, radius) {
  const upper = { positions: [], normals: [], colors: [], indices: [], locked: [] };
  const above = new Map(), below = new Map();
  const distances = mesh.locked.map((_, i) => distance(...mesh.positions.slice(3 * i, 3 * i + 3)));
  for (let i = 0; i < mesh.indices.length; i += 3) {
    const tri = mesh.indices.slice(i, i + 3);
    const down = distances[tri[0]] + distances[tri[1]] + distances[tri[2]] < 0;
    const dst = down ? lower : upper, remap = down ? below : above;
    for (const v of tri) {
      if (!remap.has(v)) {
        remap.set(v, dst.locked.length);
        for (const key of ["positions", "normals", "colors"])
          dst[key].push(...mesh[key].slice(3 * v, 3 * v + 3));
        dst.locked.push(mesh.locked[v]);
      }
      dst.indices.push(remap.get(v));
    }
  }
  // The GLB duplicates a vertex at the UV seam of each wooden leg.
  const shared = [...below.keys()].filter((v) => above.has(v));
  const seam = [...new Map(shared.map((v) => [mesh.positions.slice(3 * v, 3 * v + 3).join(), v])).values()];
  if (!seam.length) throw new Error("Missing leg joint in character master");
  cap(upper, seam.map((v) => above.get(v)), -radius);
  cap(lower, seam.map((v) => below.get(v)), radius * 0.87);
  Object.assign(mesh, upper);
}

export function splitKnee(mesh, shin) {
  // The knee ring is slightly tilted, perpendicular to the local leg direction.
  cut(mesh, shin, (x, y, z) => 0.341 * (y - 2.399) - 0.047 * (Math.abs(x) - 0.777)
    + 0.016 * (Math.sign(x) * z - 0.026), 0.224);
}

export function splitCactus(mesh, front, back) {
  cut(mesh, front, (x, y, z) => z > 0 ? y - 1.06 : 1, 0.29);
  cut(mesh, back, (x, y, z) => z < 0 ? y - 1.07 : 1, 0.29);
}

export function splitTrunk(mesh, trunk) {
  cut(mesh, trunk, (x, y, z) => z > 0.9 ? y - 1.60 : 1, 0.11);
}
