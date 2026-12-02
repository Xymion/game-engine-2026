#pragma once
#include <chrono>
class Time {
public:

    static Time& Instance() {
        static Time instance;
        return instance;
    };


    // Disable copy constructor
    Time(const Time&) = delete;
    // Disable move constructor
    Time(Time&&) = delete;
    // Disable copy assignment
    Time& operator=(const Time&) = delete;
    // Disable move assignment
    Time& operator=(Time&&) = delete;



    void Update();
    auto GetDeltaTime() const { return deltaTime; };
    float deltaTime = 0.0f;

private:

    Time();
    ~Time() = default;

    static constexpr float MAX_DELTA_TIME = 1.0f / 30.0f;
    std::chrono::steady_clock::time_point m_LastTime;

};