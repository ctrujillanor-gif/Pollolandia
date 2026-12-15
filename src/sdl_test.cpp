#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <cstdio>

int main(int, char**) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Pollolandia | Prueba SDL3", 960, 540, 0, &window, &renderer)) {
        std::fprintf(stderr, "SDL_CreateWindowAndRenderer: %s\n", SDL_GetError());
        SDL_Quit();
        return 2;
    }
    const bool vsync = SDL_SetRenderVSync(renderer, 1);
    std::printf("SDL3 OK | renderer: %s\n", SDL_GetRendererName(renderer));
    bool running = true;
    int result = 0;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT ||
                (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE)) {
                running = false;
            }
        }
        if (!running) break;
        const SDL_FRect tile{430.0f, 195.0f, 100.0f, 100.0f};
        if (!SDL_SetRenderDrawColor(renderer, 33, 65, 44, 255) ||
            !SDL_RenderClear(renderer) ||
            !SDL_SetRenderDrawColor(renderer, 245, 203, 79, 255) ||
            !SDL_RenderFillRect(renderer, &tile) ||
            !SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255) ||
            !SDL_RenderDebugText(renderer, 24.0f, 24.0f, "POLLOLANDIA - SDL3 OK | ESC para salir") ||
            !SDL_RenderPresent(renderer)) {
            std::fprintf(stderr, "Render: %s\n", SDL_GetError());
            result = 3;
            break;
        }
        if (!vsync) SDL_Delay(16);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    if (result == 0) std::puts("CIERRE CORRECTO");
    return result;
}
