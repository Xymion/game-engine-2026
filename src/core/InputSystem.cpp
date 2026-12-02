#include "InputSystem.hpp"

InputManager& InputManager::Instance() {
    if (instance == nullptr) {
        instance = new InputManager();
    }
    return *instance;
}

void InputManager::Update() {
    KeyDown.clear();
    KeyUp.clear();
    MouseDown.clear();
    MouseUp.clear();
}

void InputManager::ProcessEvent(const SDL_Event& event) {
    if (event.type == SDL_EVENT_KEY_DOWN) {
        const SDL_Keycode key = event.key.key;
        if (!event.key.repeat) {
            KeyDown.insert(key);
        }
        KeyPressed.insert(key);
    }
    else if (event.type == SDL_EVENT_KEY_UP) {
        const SDL_Keycode key = event.key.key;
        KeyUp.insert(key);
        KeyPressed.erase(key);
    }
    else if (event.type == SDL_EVENT_MOUSE_MOTION) {
        mousePosition = { event.motion.x, event.motion.y };
    }
    else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        const unsigned int button = event.button.button;
        mousePosition = { event.button.x, event.button.y };
        MouseDown.insert(button);
        MousePressed.insert(button);
    }
    else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        const unsigned int button = event.button.button;
        mousePosition = { event.button.x, event.button.y };
        MouseUp.insert(button);
        MousePressed.erase(button);
    }
}

bool InputManager::IsKeyDown(SDL_Keycode key) const { return KeyDown.contains(key); }
bool InputManager::IsKeyUp(SDL_Keycode key) const { return KeyUp.contains(key); }
bool InputManager::IsKeyPressed(SDL_Keycode key) const { return KeyPressed.contains(key); }
bool InputManager::IsMouseDown(unsigned int mouseBtnIdx) const { return MouseDown.contains(mouseBtnIdx); }
bool InputManager::IsMouseUp(unsigned int mouseBtnIdx) const { return MouseUp.contains(mouseBtnIdx); }
bool InputManager::IsMousePressed(unsigned int mouseBtnIdx) const { return MousePressed.contains(mouseBtnIdx); }
