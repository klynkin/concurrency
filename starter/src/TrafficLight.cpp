#include <iostream>
#include <random>
#include <chrono>
#include <thread>
#include "TrafficLight.h"

/* Implementation of class "MessageQueue" */

template <typename T>
T MessageQueue<T>::receive()
{
    // FP.5a : wait for a new message and pull it from the queue
    std::unique_lock<std::mutex> lck(_mutex);
    _condition.wait(lck, [this] { return !_queue.empty(); });

    T msg = std::move(_queue.back());
    _queue.pop_back();
    return msg;
}

template <typename T>
void MessageQueue<T>::send(T &&msg)
{
    // FP.4a : add a new message to the queue and notify a waiting receiver
    std::lock_guard<std::mutex> lck(_mutex);
    _queue.clear(); // only the latest phase is relevant
    _queue.push_back(std::move(msg));
    _condition.notify_one();
}

/* Implementation of class "TrafficLight" */

TrafficLight::TrafficLight()
{
    _currentPhase = TrafficLightPhase::red;
    _stopRequested = false;
}

TrafficLight::~TrafficLight()
{
    // let cycleThroughPhases finish so the base class can join the thread
    _stopRequested = true;
}

void TrafficLight::waitForGreen()
{
    // FP.5b : block until a green phase is received
    while (true)
    {
        if (_messages.receive() == TrafficLightPhase::green)
            return;
    }
}

TrafficLightPhase TrafficLight::getCurrentPhase()
{
    return _currentPhase;
}

void TrafficLight::simulate()
{
    // FP.2b : start the phase cycling in a thread
    threads.emplace_back(std::thread(&TrafficLight::cycleThroughPhases, this));
}

// virtual function which is executed in a thread
void TrafficLight::cycleThroughPhases()
{
    // FP.2a : toggle the phase every 4-6 seconds and publish the new phase
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> distr(4000, 6000);

    int cycleDuration = distr(gen);
    auto lastUpdate = std::chrono::system_clock::now();

    while (!_stopRequested)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));

        long timeSinceLastUpdate = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - lastUpdate).count();
        if (timeSinceLastUpdate >= cycleDuration)
        {
            _currentPhase = (_currentPhase == TrafficLightPhase::red) ? TrafficLightPhase::green : TrafficLightPhase::red;

            TrafficLightPhase phase = _currentPhase;
            _messages.send(std::move(phase));

            cycleDuration = distr(gen);
            lastUpdate = std::chrono::system_clock::now();
        }
    }
}
