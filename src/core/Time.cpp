#include "Time.hpp"
#include <chrono>

Time::Time()
    : m_LastTime(std::chrono::steady_clock::now()),
    deltaTime(0.0f)
{

}

void Time::Update()
{
   
    auto now = std::chrono::steady_clock::now();
    deltaTime = std::chrono::duration<float>(now - m_LastTime).count();
    deltaTime = std::min(deltaTime, 1.0f / 30.0f);
    m_LastTime = now;


}


