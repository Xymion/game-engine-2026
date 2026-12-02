#pragma once
#include <SDL3/SDL_events.h>
#include <unordered_set>
#include <glm/glm.hpp>

class InputManager {
public:

    static InputManager& Instance();

    InputManager(const InputManager&) = delete;
    InputManager(InputManager&&) = delete;
    InputManager& operator=(const InputManager&) = delete;
    InputManager& operator=(InputManager&&) = delete;

    // Call once per frame before processing events (clears per-frame down/up state).
    void Update();
    void ProcessEvent(const SDL_Event& event);
    bool IsKeyDown(SDL_Keycode key) const;     // pressed this frame
    bool IsKeyUp(SDL_Keycode key) const;       // released this frame
    bool IsKeyPressed(SDL_Keycode key) const;  // currently held
    bool IsMouseDown(unsigned int mouseBtnIdx) const;
    bool IsMouseUp(unsigned int mouseBtnIdx) const;
    bool IsMousePressed(unsigned int mouseBtnIdx) const;
    // Mouse cursor position in window coordinates (origin top-left, y down).
    glm::vec2 GetMousePosition() const { return mousePosition; }

private:
    InputManager() = default;
    ~InputManager() = default;

    static inline InputManager* instance;
    std::unordered_set<SDL_Keycode> KeyDown;
    std::unordered_set<SDL_Keycode> KeyUp;
    std::unordered_set<SDL_Keycode> KeyPressed;
    std::unordered_set<unsigned int> MouseDown;
    std::unordered_set<unsigned int> MouseUp;
    std::unordered_set<unsigned int> MousePressed;
    glm::vec2 mousePosition{ 0.f };
};
