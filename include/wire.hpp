// wire.hpp
#pragma once
#include "grid.hpp"
#include <SDL3/SDL.h>
#include <map>

enum class WireJoint {
  STRAIGHT,
  ELBOW,
  T_JOINT,
  CROSS_JOINT,
};

class Wire {
public:
  SDL_Texture *baseTex; // wire_h01.png or equivalent
  std::map<WireJoint, SDL_Texture *> textures;

  Wire(SDL_Renderer *renderer) {
    // load each texture variant

    baseTex = loadTex(renderer, "assets/wire_straight.png");

    textures[WireJoint::ELBOW] = loadTex(renderer, "assets/wire_elbow.png");
    textures[WireJoint::T_JOINT] = loadTex(renderer, "assets/wire_t_joint.png");
    textures[WireJoint::CROSS_JOINT] =
        loadTex(renderer, "assets/wire_cross_joint.png");
  }

  ~Wire() {
    for (auto &[joint, tex] : textures)
      SDL_DestroyTexture(tex);
  }

  // Place a wire on the grid, updating neighbours automatically
  void place(Grid &grid, GridCoord coord, float rotation) {
    grid.cells[coord] = {baseTex, rotation};
    updateRegion(grid, coord);
  }

  // Remove a wire from the grid, updating neighbours automatically
  void remove(Grid &grid, GridCoord coord) {
    grid.cells.erase(coord);
    updateRegion(grid, coord);
  }

private:
  SDL_Texture *loadTex(SDL_Renderer *renderer, const char *path) {
    char *full = nullptr;
    SDL_asprintf(&full, "%s%s", SDL_GetBasePath(), path);
    SDL_Surface *surf = SDL_LoadPNG(full);
    SDL_free(full);
    SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_DestroySurface(surf);
    return tex;
  }

  // Update a cell and its 4 neighbours
  void updateRegion(Grid &grid, GridCoord coord) {
    GridCoord neighbours[4] = {
        {coord.x, coord.y - 1},
        {coord.x + 1, coord.y},
        {coord.x, coord.y + 1},
        {coord.x - 1, coord.y},
    };
    updateCell(grid, coord);
    for (auto &n : neighbours)
      updateCell(grid, n);
  }

  enum class Side { TOP, RIGHT, BOTTOM, LEFT };

  Side oppositeSide(Side s) {
    switch (s) {
    case Side::TOP:
      return Side::BOTTOM;
    case Side::BOTTOM:
      return Side::TOP;
    case Side::LEFT:
      return Side::RIGHT;
    case Side::RIGHT:
      return Side::LEFT;
    }
  }

  std::pair<Side, Side> getOpenSides(float rotation) {
    int r = (int)rotation % 360;
    if (r == 0 || r == 180)
      return {Side::LEFT, Side::RIGHT};
    else
      return {Side::TOP, Side::BOTTOM};
  }

  void updateCell(Grid &grid, GridCoord coord) {
    if (!grid.cells.count(coord))
      return;

    GridCoord neighbours[4] = {
        {coord.x, coord.y - 1}, // TOP    bit0
        {coord.x + 1, coord.y}, // RIGHT  bit1
        {coord.x, coord.y + 1}, // BOTTOM bit2
        {coord.x - 1, coord.y}, // LEFT   bit3
    };
    Side sides[4] = {Side::TOP, Side::RIGHT, Side::BOTTOM, Side::LEFT};

    auto [myA, myB] = getOpenSides(grid.cells[coord].rotation);

    int triggerMask =
        0; // asymmetric: did a perpendicular neighbour feed into us?
    int neighbourMask = 0; // symmetric: where are all connected neighbours?

    for (int i = 0; i < 4; i++) {
      if (!grid.cells.count(neighbours[i]))
        continue;

      Side mySideTowardNeighbour = sides[i];
      Side neighbourSideTowardMe = oppositeSide(sides[i]);

      auto [nA, nB] = getOpenSides(grid.cells[neighbours[i]].rotation);

      bool myEndFacesNeighbour =
          (mySideTowardNeighbour == myA || mySideTowardNeighbour == myB);
      bool neighbourEndFacesMe =
          (neighbourSideTowardMe == nA || neighbourSideTowardMe == nB);

      // Trigger: neighbour feeds into us and we don't feed into them
      if (neighbourEndFacesMe && !myEndFacesNeighbour)
        triggerMask |= (1 << i);

      // Neighbour mask: any wire that connects to us in any way
      if (neighbourEndFacesMe || myEndFacesNeighbour)
        neighbourMask |= (1 << i);
    }

    float placementRotation = grid.cells[coord].rotation;
    float jointRotation = 0.0f;

    if (triggerMask != 0) {
      // A joint is needed — use neighbourMask to determine facing
      std::optional<WireJoint> joint =
          classifyMask(neighbourMask, jointRotation);
      if (joint.has_value()) {
        grid.cells[coord].texture = textures[joint.value()];
        grid.cells[coord].rotation = jointRotation;
        return;
      }
    }

    // No joint — restore base texture and placement rotation
    grid.cells[coord].texture = baseTex;
    grid.cells[coord].rotation = placementRotation;
  }

  std::optional<WireJoint> classifyMask(int mask, float &outRotation) {
    int count = __builtin_popcount(mask);
    outRotation = 0.0f;

    if (count == 0)
      return std::nullopt;

    switch (count) {
    case 1:
    case 2:
      if (mask == 0b0001) {
        outRotation = 0.0f;
        return WireJoint::ELBOW;
      } // TOP only
      if (mask == 0b0010) {
        outRotation = 90.0f;
        return WireJoint::ELBOW;
      } // RIGHT only
      if (mask == 0b0100) {
        outRotation = 180.0f;
        return WireJoint::ELBOW;
      } // BOTTOM only
      if (mask == 0b1000) {
        outRotation = 270.0f;
        return WireJoint::ELBOW;
      } // LEFT only
      if (mask == 0b1001) {
        outRotation = 0.0f;
        return WireJoint::ELBOW;
      } // LEFT+TOP
      if (mask == 0b0011) {
        outRotation = 90.0f;
        return WireJoint::ELBOW;
      } // TOP+RIGHT
      if (mask == 0b0110) {
        outRotation = 180.0f;
        return WireJoint::ELBOW;
      } // RIGHT+BOTTOM
      if (mask == 0b1100) {
        outRotation = 270.0f;
        return WireJoint::ELBOW;
      } // BOTTOM+LEFT
      return std::nullopt; // straight (0101 or 1010) — shouldn't reach here
                           // given asymmetric mask

    case 3:
      if (mask == 0b1101) {
        outRotation = 0.0f;
        return WireJoint::T_JOINT;
      }
      if (mask == 0b1011) {
        outRotation = 90.0f;
        return WireJoint::T_JOINT;
      }
      if (mask == 0b0111) {
        outRotation = 180.0f;
        return WireJoint::T_JOINT;
      }
      if (mask == 0b1110) {
        outRotation = 270.0f;
        return WireJoint::T_JOINT;
      }
      break;

    case 4:
      return WireJoint::CROSS_JOINT;
    }
    return std::nullopt;
  }
};
