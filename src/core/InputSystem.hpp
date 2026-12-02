#include <SDL3/SDL_events.h>
#include <unordered_set> //Fixed itself :)

class InputManager {
public:

    static InputManager& Instance();


    // Disable copy constructor
    InputManager(const InputManager&) = delete;
    // Disable move constructor
    InputManager(InputManager&&) = delete;
    // Disable copy assignment
    InputManager& operator=(const InputManager&) = delete;
    // Disable move assignment
    InputManager& operator=(InputManager&&) = delete;

    void Update();
    void ProcessEvent(const SDL_Event& event);
    bool IsKeyDown(SDL_Keycode key) const;
    bool IsKeyUp(SDL_Keycode key) const;
    bool IsKeyPressed(SDL_Keycode key) const;
    bool IsMouseDown(unsigned int mouseBtnIdx) const;
    bool IsMouseUp(unsigned int mouseBtnIdx) const;
    bool IsMousePressed(unsigned int mouseBtnIdx) const;

   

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
};