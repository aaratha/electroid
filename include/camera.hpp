#pragma once

#include <SDL3/SDL_render.h>

#include "globals.hpp"

struct Camera {
    SDL_FPoint position = {0, 0};  // world position of camera center
    float zoom = 1.0f;

    SDL_FPoint worldToScreen(SDL_FPoint world) const {
        return {
            (world.x - position.x) * zoom + WINDOW_WIDTH  / 2.0f,
            (world.y - position.y) * zoom + WINDOW_HEIGHT / 2.0f
        };
    }

    SDL_FPoint screenToWorld(SDL_FPoint screen) const {
        return {
            (screen.x - WINDOW_WIDTH  / 2.0f) / zoom + position.x,
            (screen.y - WINDOW_HEIGHT / 2.0f) / zoom + position.y
        };
    }
};
