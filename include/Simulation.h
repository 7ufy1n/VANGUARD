#pragma once
#include <SFML/Graphics.hpp>
#include <vector>

enum class SimState {
    Ready,
    Running,
    Paused,
    Finished
};

class Simulation {
public:
    explicit Simulation(const std::vector<sf::Vector2f>& route);

    void setRoute(const std::vector<sf::Vector2f>& route, bool resetToStart);
    void setSpeedMultiplier(float multiplier);
    float getSpeedMultiplier() const;

    void start();
    void pause();
    void reset();
    void update(float dt);
    void draw(sf::RenderWindow& window) const;

    SimState getState() const;
    size_t getCurrentSegment() const;
    sf::Vector2f getPosition() const;
    float getDistanceTraveled() const;
    float getHeadingDegrees() const;
    float getEffectiveSpeed() const;

private:
    std::vector<sf::Vector2f> waypoints;
    std::vector<sf::Vector2f> trail;
    size_t segmentIndex = 0;
    sf::Vector2f position{0.f, 0.f};
    float baseSpeed = 140.f;
    float speedMultiplier = 1.0f;
    float distanceTraveled = 0.f;
    float headingRad = 0.f;
    float pulseTimer = 0.f;
    float trailTimer = 0.f;
    SimState state = SimState::Ready;
};
