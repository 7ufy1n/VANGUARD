#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "Logger.h"
#include "Map.h"
#include "Simulation.h"

class App {
public:
    App();
    void run();

private:
    void handleEvents();
    void handleLeftClick(sf::Vector2f mousePos);
    void handleRightClick(sf::Vector2f mousePos);
    void triggerStart();
    void triggerPause();
    void triggerReset();
    void setSpeed(float multiplier, const std::string& tag);
    void resetDefaultRoute();
    void update(float dt);
    void render();
    void renderStartup();
    void drawLogo(sf::Vector2f center, float scale);

    sf::RenderWindow window;
    sf::Clock clock;
    sf::Font font;
    bool fontLoaded = false;

    Map map;
    Simulation simulation;
    Logger logger;

    SimState lastState = SimState::Ready;
    size_t lastSegment = 0;
    std::string activeAlertZone;
    float animClock = 0.f;
    float bootTimer = 0.f;
    const float bootDuration = 2.2f;
    float alarmTimer = 0.f;
    bool alarmHighTone = true;
    std::string noticeText;
    float noticeTimer = 0.f;

    sf::FloatRect startBtn;
    sf::FloatRect pauseBtn;
    sf::FloatRect resetBtn;
    sf::FloatRect speedHalfBtn;
    sf::FloatRect speedOneBtn;
    sf::FloatRect speedTwoBtn;
    sf::FloatRect defaultRouteBtn;
    sf::FloatRect saveBtn;
    sf::FloatRect loadBtn;
    sf::FloatRect clearHazardsBtn;
};

