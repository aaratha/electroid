#pragma once

#include <SDL3/SDL_render.h>

#include <unordered_map>

#include "camera.hpp"

constexpr int CELL_SIZE = 32;

struct GridCoord {
  int x, y;
  bool operator==(const GridCoord &o) const { return x == o.x && y == o.y; }
};

struct GridCoordHash {
  size_t operator()(const GridCoord &c) const {
    return std::hash<int>()(c.x) ^ (std::hash<int>()(c.y) << 16);
  }
};

struct Cell {
  SDL_Texture *texture = nullptr;
  float rotation = 0.0f; // degrees: 0, 90, 180, 270
};

using GridMap = std::unordered_map<GridCoord, Cell, GridCoordHash>;

class Grid {
public:
  GridMap cells;

  // Convert a world position to the grid cell it lands on
  GridCoord worldToCell(SDL_FPoint world) const {
    return {(int)std::floor(world.x / CELL_SIZE),
            (int)std::floor(world.y / CELL_SIZE)};
  }

  void setCell(GridCoord coord, Cell cell) { cells[coord] = cell; }

  void clearCell(GridCoord coord) { cells.erase(coord); }

  void draw(SDL_Renderer *renderer, const Camera &camera) const {
    for (auto &[coord, cell] : cells) {
      if (!cell.texture)
        continue;

      SDL_FPoint worldPos = {(float)(coord.x * CELL_SIZE),
                             (float)(coord.y * CELL_SIZE)};

      SDL_FPoint screenPos = camera.worldToScreen(worldPos);
      float screenSize = CELL_SIZE * camera.zoom;

      SDL_FRect dst = {screenPos.x, screenPos.y, screenSize, screenSize};

      // Rotate around the center of the cell
      SDL_FPoint center = {screenSize / 2.0f, screenSize / 2.0f};

      SDL_RenderTextureRotated(renderer, cell.texture,
                               NULL, // src rect (NULL = full texture)
                               &dst, cell.rotation, &center, SDL_FLIP_NONE);
    }
  }

  // Optionally draw grid lines for debugging
  void drawGrid(SDL_Renderer *renderer, const Camera &camera) const {
    SDL_SetRenderDrawColor(renderer, 60, 60, 60, 255);

    // Draw enough lines to cover the screen
    int cellsX = (int)(WINDOW_WIDTH / (CELL_SIZE * camera.zoom)) + 2;
    int cellsY = (int)(WINDOW_HEIGHT / (CELL_SIZE * camera.zoom)) + 2;

    // Find top-left cell in view
    SDL_FPoint topLeft = camera.screenToWorld({0, 0});
    int startX = (int)std::floor(topLeft.x / CELL_SIZE);
    int startY = (int)std::floor(topLeft.y / CELL_SIZE);

    for (int x = startX; x <= startX + cellsX; x++) {
      SDL_FPoint a = camera.worldToScreen(
          {(float)(x * CELL_SIZE), (float)(startY * CELL_SIZE)});
      SDL_FPoint b = camera.worldToScreen(
          {(float)(x * CELL_SIZE), (float)((startY + cellsY) * CELL_SIZE)});
      SDL_RenderLine(renderer, a.x, a.y, b.x, b.y);
    }
    for (int y = startY; y <= startY + cellsY; y++) {
      SDL_FPoint a = camera.worldToScreen(
          {(float)(startX * CELL_SIZE), (float)(y * CELL_SIZE)});
      SDL_FPoint b = camera.worldToScreen(
          {(float)((startX + cellsX) * CELL_SIZE), (float)(y * CELL_SIZE)});
      SDL_RenderLine(renderer, a.x, a.y, b.x, b.y);
    }
  }

  void drawPreview(SDL_Renderer *renderer, const Camera &camera,
                   SDL_FPoint mouseScreen, SDL_Texture *tex,
                   float rotation) const {
    SDL_FPoint worldPos = camera.screenToWorld(mouseScreen);
    GridCoord hoveredCell = worldToCell(worldPos);

    SDL_FPoint cellWorld = {(float)(hoveredCell.x * CELL_SIZE),
                            (float)(hoveredCell.y * CELL_SIZE)};
    SDL_FPoint cellScreen = camera.worldToScreen(cellWorld);
    float screenSize = CELL_SIZE * camera.zoom;

    SDL_FRect dst = {cellScreen.x, cellScreen.y, screenSize, screenSize};
    SDL_FPoint center = {screenSize / 2.0f, screenSize / 2.0f};

    // Draw semi-transparent preview
    SDL_SetTextureAlphaMod(tex, 150);
    SDL_RenderTextureRotated(renderer, tex, NULL, &dst, rotation, &center,
                             SDL_FLIP_NONE);
    SDL_SetTextureAlphaMod(tex, 255); // restore
  }
};
