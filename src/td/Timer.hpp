#pragma once

namespace td
{
	// Countdown timer (same idea as the Timer class of the "Tower Base Defense" tutorial).
	// Counts down with delta time; "is zero" means the time is up.
	class Timer
	{
	public:
		explicit Timer(float timeMax, float timeCurrent = 0.f) : timeMax(timeMax), timeCurrent(timeCurrent) {}

		void CountDown(float dT)
		{
			timeCurrent -= dT;
			if (timeCurrent < 0.f) timeCurrent = 0.f;
		}
		void ResetToMax() { timeCurrent = timeMax; }
		bool TimeIsZero() const { return timeCurrent <= 0.f; }
		float GetTime() const { return timeCurrent; }

	private:
		float timeMax;
		float timeCurrent;
	};
}
