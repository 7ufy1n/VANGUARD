#include "Simulation.h"
#include <cmath>
#include <cstdint>

namespace {
constexpr float kPi = 3.14159265f;
}

Simulation::Simulation(const std::vector<sf::Vector2f>& route)
    : waypoints(route) {
    reset();
}

void Simulation::setRoute(const std::vector<sf::Vector2f>& route, bool resetToStart) {
    waypoints = route;
    if (resetToStart) {
        reset();
    } else if (state == SimState::Finished && segmentIndex + 1 < waypoints.size()) {
        state = SimState::Paused;
    }
}

void Simulation::setSpeedMultiplier(float multiplier) {
    speedMultiplier = multiplier;
}

float Simulation::getSpeedMultiplier() const {
    return speedMultiplier;
}

void Simulation::start() {
    if (waypoints.size() < 2) {
        return;
    }
    if (state == SimState::Finished) {
        reset();
    }
    state = SimState::Running;
}

void Simulation::pause() {
    if (state == SimState::Running) {
        state = SimState::Paused;
    }
}

void Simulation::reset() {
    segmentIndex = 0;
    distanceTraveled = 0.f;
    trail.clear();
    position = waypoints.empty() ? sf::Vector2f{0.f, 0.f} : waypoints.front();
    if (waypoints.size() >= 2) {
        const sf::Vector2f d = waypoints[1] - waypoints[0];
        headingRad = std::atan2(d.y, d.x);
    } else {
        headingRad = 0.f;
    }
    state = SimState::Ready;
}

void Simulation::update(float dt) {
    pulseTimer += dt * 1.9f;
    if (pulseTimer > 1.f) {
        pulseTimer -= 1.f;
    }

    if (state != SimState::Running || segmentIndex + 1 >= waypoints.size()) {
        return;
    }

    const sf::Vector2f target = waypoints[segmentIndex + 1];
    const sf::Vector2f diff = target - position;
    const float dist = std::sqrt(diff.x * diff.x + diff.y * diff.y);
    const float step = getEffectiveSpeed() * dt;

    if (dist > 0.001f) {
        headingRad = std::atan2(diff.y, diff.x);
    }

    trailTimer += dt;
    if (trailTimer >= 0.045f) {
        trailTimer = 0.f;
        trail.push_back(position);
        if (trail.size() > 85) {
            trail.erase(trail.begin());
        }
    }

    if (dist <= step) {
        distanceTraveled += dist;
        position = target;
        ++segmentIndex;
        if (segmentIndex + 1 >= waypoints.size()) {
            state = SimState::Finished;
        }
    } else {
        position += (diff / dist) * step;
        distanceTraveled += step;
    }
}

void Simulation::draw(sf::RenderWindow& window) const {
    if (waypoints.empty()) {
        return;
    }

    for (size_t i = 0; i < trail.size(); ++i) {
        const float ratio = static_cast<float>(i + 1) / static_cast<float>(trail.size());
        sf::CircleShape crumb(2.2f + ratio * 1.6f);
        crumb.setOrigin({crumb.getRadius(), crumb.getRadius()});
        crumb.setPosition(trail[i]);
        crumb.setFillColor(sf::Color(226, 232, 240, static_cast<std::uint8_t>(95.f * ratio)));
        window.draw(crumb);
    }

    const float pulseRadius = 15.f + pulseTimer * 22.f;
    const auto pulseAlpha = static_cast<std::uint8_t>((1.f - pulseTimer) * 95.f);
    sf::CircleShape radar(pulseRadius);
    radar.setOrigin({pulseRadius, pulseRadius});
    radar.setPosition(position);
    radar.setFillColor(sf::Color::Transparent);
    radar.setOutlineThickness(1.4f);
    radar.setOutlineColor(sf::Color(56, 189, 248, pulseAlpha));
    window.draw(radar);

    const sf::Angle rot = sf::radians(headingRad);

    if (state == SimState::Running) {
        const float flameLen = 10.f + pulseTimer * 7.f;
        sf::ConvexShape flame(3);
        flame.setPoint(0, {-13.f, -3.5f});
        flame.setPoint(1, {-13.f - flameLen, 0.f});
        flame.setPoint(2, {-13.f, 3.5f});
        flame.setPosition(position);
        flame.setRotation(rot);
        flame.setFillColor(sf::Color(249, 115, 22, 230));
        window.draw(flame);
    }

    sf::ConvexShape wings(4);
    wings.setPoint(0, {6.f, 0.f});
    wings.setPoint(1, {-9.f, -13.f});
    wings.setPoint(2, {-12.f, 0.f});
    wings.setPoint(3, {-9.f, 13.f});
    wings.setPosition(position);
    wings.setRotation(rot);
    wings.setFillColor(sf::Color(148, 163, 184));
    wings.setOutlineThickness(1.1f);
    wings.setOutlineColor(sf::Color(15, 23, 42));
    window.draw(wings);

    sf::ConvexShape body(5);
    body.setPoint(0, {18.f, 0.f});
    body.setPoint(1, {5.f, -4.f});
    body.setPoint(2, {-13.f, -3.2f});
    body.setPoint(3, {-13.f, 3.2f});
    body.setPoint(4, {5.f, 4.f});
    body.setPosition(position);
    body.setRotation(rot);
    body.setFillColor(sf::Color(226, 232, 240));
    body.setOutlineThickness(1.f);
    body.setOutlineColor(sf::Color(30, 41, 59));
    window.draw(body);

    sf::ConvexShape canopy(4);
    canopy.setPoint(0, {10.f, 0.f});
    canopy.setPoint(1, {3.f, -2.2f});
    canopy.setPoint(2, {-2.f, 0.f});
    canopy.setPoint(3, {3.f, 2.2f});
    canopy.setPosition(position);
    canopy.setRotation(rot);
    canopy.setFillColor(sf::Color(56, 189, 248));
    window.draw(canopy);
}

SimState Simulation::getState() const {
    return state;
}

size_t Simulation::getCurrentSegment() const {
    return segmentIndex;
}

sf::Vector2f Simulation::getPosition() const {
    return position;
}

float Simulation::getDistanceTraveled() const {
    return distanceTraveled;
}

float Simulation::getHeadingDegrees() const {
    float deg = headingRad * (180.f / kPi);
    if (deg < 0.f) {
        deg += 360.f;
    }
    return deg;
}

float Simulation::getEffectiveSpeed() const {
    return baseSpeed * speedMultiplier;
}
