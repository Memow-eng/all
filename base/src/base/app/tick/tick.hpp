#include <chrono>
#include <thread>

class Tick 
{
    public:
        Tick(long long ms) : interval_ms(ms), last_time(std::chrono::high_resolution_clock::now()) {}

        void Wait() 
        {
            while (true) 
            {
                auto now = std::chrono::high_resolution_clock::now();
                auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_time).count();

                if (elapsed >= interval_ms) 
                {
                    last_time = now;
                    return;
                }
                std::this_thread::sleep_for(std::chrono::nanoseconds(100)); 
            }
        }

    private:
        long long interval_ms;
        std::chrono::high_resolution_clock::time_point last_time;
};
