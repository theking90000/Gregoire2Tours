import { merge } from "../../assets/modeling/index.mjs";
import { block, limestone, zinc } from "../../assets/belgium/masonry.mjs";

// Compact studies of how the pieces fit together, at the same scale.
// Positions are in metres, headings in degrees. Only the gallery uses them.
export function scenes(models) {
  function row(ids, start, front) {
    return ids.map((id) => {
      const [width, , depth] = models.get(id).size;
      start += width;
      return [id, start - width / 2, front - depth / 2];
    });
  }

  const plinth = (width, depth, z, color = "ground") => block(0, -1.02, z, width, 1, depth, color);
  return [
    {
      id: "views.mons", name: "Mons · La Grand-Place", angle: [24, 21],
      ground: merge(
        plinth(134, 72, -3),
        [-1, 1].map((s) => block(0, -0.02, 16 + 12 * s, 119, 0.02, 0.48, "port.slab")),
      ),
      parts: [
        ["mons.belfry", -35, -29], ["mons.town-hall", 0, -8.55],
        ...row(["mons.yellow-cafe", "mons.brewers-house", "mons.golden-fleece", "mons.george-chapel"], -64.5, 0),
        ...row(["mons.crown-hotel", "mons.royal-theatre"], 16.8, 0),
        ["mons.carousel", 10, 21], ["mons.lumecon-dragon", -4, 17, -63],
        ...[-52, -46, -40, -34, -28, 22, 28, 34].map((x) => ["street.terrace", x, 6]),
        ...[-49, -19, 19, 42].map((x) => ["street.lime-tree", x, 12]),
        ...[-30, -12, 12, 30].map((x) => ["street.lantern", x, 9]),
      ],
    },
    {
      id: "views.station", name: "Mons · La gare-passerelle", angle: [37, 29],
      ground: merge(
        plinth(142, 223, 1, "port.edge"),
        block(0, -0.02, -14.9, 142, 0.02, 61.2, zinc),
        [27, 46].map((z) => block(0, -0.02, z, 142, 0.02, 8.67, limestone)),
      ),
      parts: [
        ["mons.station", 0, 0], ["mons.sign", 11, 106],
        ["mons.local-train", 32, -5.95, 90, 0.26], ["mons.local-train", -30, -30.05, -90, 0.26],
        ...[-1, 1].flatMap((side) => [-32, -23, -14].map((x) => ["street.lime-tree", side * x, 83])),
      ],
    },
    {
      id: "views.brussels", name: "Bruxelles · Le tapis de fleurs", angle: [35, 38],
      ground: merge(
        plinth(148, 138, -17, "port.concrete"),
        block(0, -0.02, 0, 110, 0.02, 61, "ground"),
      ),
      parts: [
        ["brussels.flower-carpet", 0, 0], ["brussels.town-hall", -16, -57],
        ["brussels.kings-house", 0, 41, 180], ["brussels.dukes", 63, 0, -90],
        ...row(["brussels.golden-tree", "brussels.swan", "brussels.star"], 20.45, -31),
        ...row(["brussels.fox", "brussels.horn", "brussels.wolf", "brussels.bag",
          "brussels.wheelbarrow", "brussels.king-of-spain"], -29.75, -55).map(([id, x, z]) => [id, z, -x, 90]),
        ...[-19, -13, -7, 7, 13, 19].map((z) => ["street.terrace", -49, z]),
        ...[-42, -24, 24, 42].flatMap((x) => [-24, 24].map((z) => ["street.lantern", x, z])),
      ],
    },
    {
      id: "views.ixelles", name: "Ixelles · Les étangs et Flagey", angle: [-32, 23],
      ground: merge(
        plinth(144, 132, -3),
        block(0, -0.02, 23, 144, 0.02, 5.2, limestone),
        [-0.72, 0.72].map((dz) => block(0, 0, 23 + dz, 144, 0.045, 0.17, zinc)),
      ),
      parts: [
        ["ixelles.flagey", 12, -30], ["ixelles.holy-cross", -47, -21, 28],
        ["ixelles.pond", 0, 46], ["ixelles.chip-stand", -25, 16, -20],
        ["ixelles.tram", 11, 23, -90], ["ixelles.stop", 0, 19],
        ...row(["ixelles.sterner", "ixelles.twins", "ixelles.town-house", "ixelles.flemish-gable",
          "ixelles.cafe"], -38, -54).map(([id, x, z]) => [id, -z, x, -90]),
        ...[-35, -25, -15, 15, 25, 35].map((x) => ["street.lime-tree", x, 30]),
        ...[-5, 1, 7, 13].map((x) => ["street.terrace", x, 11]),
      ],
    },
    {
      id: "views.houzeau", name: "Mons · Boulevard Dolez", angle: [-31, 22],
      ground: merge(
        plinth(86, 74, 0, "port.edge"),
        block(22, -0.02, 19.5, 38, 0.02, 20, "farm.grass"),
      ),
      parts: [
        ["mons.houzeau", 0, 0], ["street.postbox", -30.4, 9.1, -50],
        ...[6, 18, 30].map((x) => ["street.lime-tree", x, 25]),
        ...[-30, -18].map((z) => ["street.lime-tree", -25, z]),
      ],
    },
    {
      id: "views.solbosch", name: "ULB · Avenue Franklin Roosevelt", angle: [-21, 21],
      ground: merge(
        plinth(164, 112, 16),
        block(0, -0.02, 42, 75, 0.02, 39, "farm.grass"),
        block(0, 0, 42, 6, 0.03, 39, "ground"),
      ),
      parts: [
        ["solbosch.building-a", 0, 0], ["solbosch.faculty-steps", -59, 43],
        ["solbosch.wayfinder", -6, 64], ["solbosch.cycle-shelter", 63, 24],
        ...[-68, -51].map((x) => ["solbosch.brick-column", x, 51]),
        ...[-1, 1].flatMap((s) => [31, 41, 51].map((z) => ["street.lime-tree", s * 31, z])),
        ...[28, 45, 54].map((z) => ["solbosch.study-table", 17, z]),
      ],
    },
    {
      id: "views.group-g", name: "ULB · Bâtiment U et square Groupe G", angle: [162, 34],
      ground: merge(
        plinth(149, 95, -3),
        block(0, -0.02, -10, 52, 0.02, 46, "farm.grass"),
        block(0, 0, -10, 7, 0.02, 46, "ground"),
      ),
      parts: [
        ["solbosch.building-u", 0, 0], ["solbosch.group-g", 0, -23, 180, 0.02],
        ["solbosch.wayfinder", -23, 14, 180], ["solbosch.cycle-shelter", 15, 17, 180],
        ...[-1, 1].flatMap((s) => [-28, -11, 6].map((z) => ["street.lime-tree", s * 21, z])),
        ...[-6, 5].map((z) => ["solbosch.study-table", 9, z]),
      ],
    },
    {
      id: "views.janson", name: "ULB · Auditoire Janson", angle: [25, 28],
      ground: merge(
        plinth(87, 109, 3),
        ...[-1, 1].map((s) => block(s * 22, -0.02, 46, 34, 0.02, 16, "farm.grass")),
      ),
      parts: [
        ["solbosch.building-j", 0, 0], ["solbosch.wayfinder", 6, 38],
        ...[-1, 1].flatMap((s) => [-32, -19, 11, 47].map((z) => ["street.lime-tree", s * 33, z])),
      ],
    },
  ];
}
