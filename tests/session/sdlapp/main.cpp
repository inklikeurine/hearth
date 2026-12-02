// SPDX-License-Identifier: GPL-3.0-or-later
//
// hearth-sdlapp NAME LOG: an SDL app with one text box, focused from the start,
// for the session test. SDL is what Moonlight is built on. Its app ID is NAME;
// it writes to the file LOG what's in the box after each change ("sdl TEXT"),
// and "sdl accepted" for Enter.
#include <SDL3/SDL.h>

#include <fstream>
#include <string>

namespace {

// Takes the last character off, however many bytes it has in UTF-8.
void dropLast(std::string &text)
{
    while (!text.empty()) {
        const auto byte = static_cast<unsigned char>(text.back());
        text.pop_back();
        if ((byte & 0xC0U) != 0x80U) {
            break;
        }
    }
}

} // namespace

int main(int argc, char *argv[])
{
    if (argc < 3) {
        return 2;
    }
    std::ofstream log(argv[2], std::ios::app);
    SDL_SetHint(SDL_HINT_APP_ID, argv[1]);
    // No graphics card in the test.
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        return 1;
    }
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer(argv[1], 640, 480, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        return 1;
    }
    // Where the box is, as a real app says, so the keyboard can follow its cursor.
    const SDL_Rect box { 40, 200, 560, 60 };
    SDL_SetTextInputArea(window, &box, 0);
    SDL_StartTextInput(window);

    std::string text;
    const auto changed = [&log, &text] { log << "sdl " << text << '\n' << std::flush; };
    for (bool running = true; running;) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (event.type == SDL_EVENT_TEXT_INPUT) {
                text += event.text.text;
                changed();
            } else if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_BACKSPACE) {
                dropLast(text);
                changed();
            } else if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_RETURN) {
                log << "sdl accepted\n" << std::flush;
            }
        }
        SDL_SetRenderDrawColor(renderer, 30, 30, 30, 255);
        SDL_RenderClear(renderer);
        SDL_SetRenderDrawColor(renderer, 230, 230, 230, 255);
        const SDL_FRect frame { 40, 200, 560, 60 };
        SDL_RenderRect(renderer, &frame);
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
    SDL_Quit();
    return 0;
}
