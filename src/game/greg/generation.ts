// Procedural generation for game

// the map of the game consists of rows of 3 lanes

export enum Tile {
  EMPTY,
  TOWER_LOW,
  TOWER_HIGH,
}

const COMPAT = {
  [Tile.EMPTY]: [],
};

export type Row = [Tile, Tile, Tile];

export class ProceduralGeneration {
  private _map: Row[];

  constructor() {
    this._map = [[Tile.EMPTY, Tile.EMPTY, Tile.EMPTY]];
  }

  public step(): Row {
    const last = this._map[this._map.length - 1];
    const row = [Tile.EMPTY, Tile.EMPTY, Tile.EMPTY] as Row;

    let count = 0;
    for (let i = 0; i < 3; i++) {
      const generate = Math.random() < 0.7;
      if (generate && count++ < 2) {
        row[i] = Math.random() < 0.5 ? Tile.TOWER_LOW : Tile.TOWER_HIGH;
      }
    }

    return row;
  }
}
