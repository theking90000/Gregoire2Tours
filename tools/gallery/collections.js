// Display-only proposals. Neither craftModels nor the shop imports this file.
// Within each row the first look belongs to Solstice, the second to Astrale.
const DESIGNS = {
  airliner: [
    ["sundial", "Cadran", "rays", "#FFF1D6", "#B72A37", "#FFB52C"],
    ["nebula", "Nebula", "orbit", "#241C46", "#8057EA", "#60EDFA"],
  ],
  biplane: [
    ["saffron", "Safran", "chevron", "#942847", "#FFB930", "#FFF2C8"],
    ["pulsar", "Pulsar", "wave", "#8C6DFF", "#171E42", "#95F8EA"],
  ],
  helicopter: [
    ["sun-halo", "Halo", "sunburst", "#283465", "#FEA63E", "#FFF2C8"],
    ["sky-arc", "Arc céleste", "diamond", "#1D2D68", "#43DDD4", "#FA95F8"],
  ],
  "flying-wing": [
    ["flare", "Éruption", "sunburst", "#822341", "#F88437", "#FFE596"],
    ["supernova", "Supernova", "diamond", "#191843", "#895DFA", "#77F8E1"],
  ],
  bizjet: [
    ["amber", "Ambre", "sunburst", "#FFEFB4", "#982140", "#FF922A"],
    ["stardust", "Poussière d’étoile", "feather", "#6AE6EF", "#1D2145", "#B4A3FF"],
  ],
  seaplane: [
    ["reef", "Récif", "peaks", "#FFD454", "#C03F43", "#FFF6DF"],
    ["tide", "Marée lunaire", "orbit", "#343873", "#9760EA", "#7CEAD7"],
  ],
  cargo: [
    ["meridian", "Méridien", "rays", "#8F2B46", "#FFE6AB", "#F58235"],
    ["quasar", "Quasar", "chevron", "#236C94", "#211942", "#ADFBFC"],
  ],
  aerobatic: [
    ["firebird", "Oiseau de feu", "feather", "#FFB42D", "#A72C3B", "#FFF4CD"],
    ["comet", "Comète", "rays", "#64DFE5", "#252147", "#E991FA"],
  ],
};

export function galleryLooks(craft) {
  return (DESIGNS[craft.id] ?? []).map(([id, name, pattern, body, main, accent], index) => ({
    id, name, pattern, colors: { body, main, accent },
    collection: index === 0 ? "Solstice" : "Astrale",
    ...(craft.id === "airliner" ? { livery: { text: name, pattern, body, color: main, accent } } : {}),
  }));
}
