#include "SDL3/SDL_init.h"
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include "camera.hpp"
#include "globals.hpp"
#include "grid.hpp"
#include "wire.hpp"

/* We will use this renderer to draw into this window every frame. */
static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_Texture *texture = NULL;
static int texture_width = 0;
static int texture_height = 0;

int main(int, char **) {
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    SDL_Log("Failed to initialize SDL: %s", SDL_GetError());
    return 1;
  }
  // UI ui;

  SDL_Surface *surface = NULL;
  char *png_path = NULL;

  int winW = WINDOW_WIDTH;
  int winH = WINDOW_HEIGHT;

  if (!SDL_CreateWindowAndRenderer("Electroid", WINDOW_WIDTH, WINDOW_HEIGHT,
                                   SDL_WINDOW_RESIZABLE, &window, &renderer)) {
    SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
    return SDL_APP_FAILURE;
  }
  SDL_SetRenderLogicalPresentation(renderer, WINDOW_WIDTH, WINDOW_HEIGHT,
                                   SDL_LOGICAL_PRESENTATION_LETTERBOX);

  SDL_asprintf(&png_path, "%sassets/wire_straight.png", SDL_GetBasePath());
  surface = SDL_LoadPNG(png_path);
  if (!surface) {
    SDL_Log("Couldn't load png: %s", SDL_GetError());
    return SDL_APP_FAILURE;
  }

  SDL_free(png_path); // done with this, the file is loaded.

  texture_width = surface->w;
  texture_height = surface->h;

  texture = SDL_CreateTextureFromSurface(renderer, surface);
  if (!texture) {
    SDL_Log("Couldn't create static texture: %s", SDL_GetError());
    return SDL_APP_FAILURE;
  }

  SDL_DestroySurface(
      surface); // done with this, the texture has a copy of the pixels now.

  // Background bg(renderer);
  Camera camera;
  Grid grid;
  Wire wire(renderer);

  float placementRotation = 0.0f;

  bool running = true;
  int mouseX = 0, mouseY = 0;

  while (running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_EVENT_QUIT)
        running = false;
      else if (event.type == SDL_EVENT_MOUSE_MOTION) {
        mouseX = event.motion.x;
        mouseY = event.motion.y;
      } else if (event.type == SDL_EVENT_MOUSE_WHEEL) {
        float zoomFactor = (event.wheel.y > 0) ? 1.1f : 0.9f;
        camera.zoom = SDL_clamp(camera.zoom * zoomFactor, 0.25f, 8.0f);
      } else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        if (event.button.button == SDL_BUTTON_LEFT) {
          SDL_FPoint screenPos = {(float)mouseX, (float)mouseY};
          SDL_FPoint worldPos = camera.screenToWorld(screenPos);
          GridCoord cell = grid.worldToCell(worldPos);
          wire.place(grid, cell, placementRotation);
        }
        if (event.button.button == SDL_BUTTON_RIGHT) {
          SDL_FPoint screenPos = {(float)mouseX, (float)mouseY};
          SDL_FPoint worldPos = camera.screenToWorld(screenPos);
          GridCoord cell = grid.worldToCell(worldPos);
          wire.remove(grid, cell);
        }
      } else if (event.type == SDL_EVENT_KEY_DOWN) { // ← guard added
        if (event.key.repeat)
          continue; // ← now safe to check
        if (event.key.key == SDLK_R) {
          placementRotation = fmod(placementRotation + 90.0f, 360.0f);
          SDL_Log("Rotation: %.0f", placementRotation); // debug
        }
      } else if (event.type == SDL_EVENT_WINDOW_RESIZED) {
        winW = event.window.data1;
        winH = event.window.data2;
      }
    }
    SDL_SetRenderDrawColor(renderer, 40, 40, 40,
                           SDL_ALPHA_OPAQUE); /* black, full alpha */
    SDL_RenderClear(renderer);                /* start with a blank canvas. */

    grid.drawGrid(renderer, camera);
    grid.draw(renderer, camera);
    grid.drawPreview(renderer, camera, {(float)mouseX, (float)mouseY}, texture,
                     placementRotation);

    SDL_RenderPresent(renderer); /* put it all on the screen! */

    SDL_Delay(16); // ~60fps
  }

  SDL_DestroyTexture(texture);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();

  return 0;
}
