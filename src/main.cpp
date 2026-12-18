#define SDL_MAIN_USE_CALLBACKS

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

constexpr int WINDOW_MINIMUM_WIDTH = 1280;
constexpr int WINDOW_MINIMUM_HEIGHT = 720;
constexpr char WINDOW_TITLE[] = "SDL3 template";
constexpr auto WINDOW_FLAGS = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;

namespace
{
    SDL_Renderer *renderer;
    SDL_Window *window;
    ImGuiStyle unscaled_style;

    bool UpdateDisplayScale()
    {
        const float display_scale = SDL_GetWindowDisplayScale(window);
        const float pixel_density = SDL_GetWindowPixelDensity(window);
        if (display_scale <= 0.0f || pixel_density <= 0.0f)
        {
            SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "Unable to get window display scale: %s", SDL_GetError());
            return false;
        }

        const float scale = display_scale / pixel_density;
        ImGuiStyle &style = ImGui::GetStyle();
        style = unscaled_style;
        style.ScaleAllSizes(scale);
        style.FontScaleDpi = scale;
        return true;
    }
} // namespace

SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv)
{
    SDL_Init(SDL_INIT_VIDEO);

    window = SDL_CreateWindow(WINDOW_TITLE, WINDOW_MINIMUM_WIDTH, WINDOW_MINIMUM_HEIGHT, WINDOW_FLAGS);
    if (window == nullptr)
    {
        SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "Unable to create a new window.");
        return SDL_APP_FAILURE;
    }

    SDL_SetWindowMinimumSize(window, WINDOW_MINIMUM_WIDTH, WINDOW_MINIMUM_HEIGHT);

    renderer = SDL_CreateRenderer(window, nullptr);
    if (renderer == nullptr)
    {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Unable to create a new renderer.");
        return SDL_APP_FAILURE;
    }

    IMGUI_CHECKVERSION();

    ImGui::CreateContext();
    unscaled_style = ImGui::GetStyle();

    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);

    if (!UpdateDisplayScale())
    {
        return SDL_APP_FAILURE;
    }

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
    SDL_RenderClear(renderer);

    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();

    ImGui::NewFrame();
    {
        if (ImGui::Begin("Hello"))
        {
            ImGui::Text("Hello, world!");
            if (ImGui::Button("Hello World"))
            {
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Hello", "Hello World", window);
            }
        }
        ImGui::End();
    }

    ImGui::EndFrame();
    ImGui::Render();

    const ImVec2 framebuffer_scale = ImGui::GetIO().DisplayFramebufferScale;
    if (!SDL_SetRenderScale(renderer, framebuffer_scale.x, framebuffer_scale.y))
    {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Unable to set renderer scale: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
    SDL_RenderPresent(renderer);

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    ImGui_ImplSDL3_ProcessEvent(event);
    if (event->type == SDL_EVENT_QUIT)
    {
        return SDL_APP_SUCCESS;
    }
    if (event->type == SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED && event->window.windowID == SDL_GetWindowID(window))
    {
        if (!UpdateDisplayScale())
        {
            return SDL_APP_FAILURE;
        }
    }

    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    SDL_Quit();
}