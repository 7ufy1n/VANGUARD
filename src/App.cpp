#include "App.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
#include <thread>
#ifdef _WIN32
#include <windows.h>
#endif

namespace {
constexpr float kPi = 3.14159265f;

std::string stateToText(SimState state) {
    switch (state) {
        case SimState::Ready:    return "READY";
        case SimState::Running:  return "RUNNING";
        case SimState::Paused:   return "PAUSED";
        case SimState::Finished: return "FINISHED";
    }
    return "READY";
}

std::string formatOneDecimal(float val) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(1) << val;
    return out.str();
}

void playDangerBeep(unsigned long freqHz, unsigned long durationMs) {
#ifdef _WIN32
    std::thread([freqHz, durationMs]() {
        Beep(freqHz, durationMs);
    }).detach();
#else
    (void)freqHz;
    (void)durationMs;
#endif
}
}

App::App()
    : window(sf::VideoMode({1100, 680}), "VANGUARD - 2D Tactical Air-Corridor Simulator"),
      simulation(map.getWaypoints()),
      logger("data/simulation_log.csv"),
      startBtn({28.f, 108.f}, {204.f, 34.f}),
      pauseBtn({28.f, 148.f}, {204.f, 34.f}),
      resetBtn({28.f, 188.f}, {204.f, 34.f}),
      speedHalfBtn({28.f, 254.f}, {62.f, 30.f}),
      speedOneBtn({99.f, 254.f}, {62.f, 30.f}),
      speedTwoBtn({170.f, 254.f}, {62.f, 30.f}),
      defaultRouteBtn({28.f, 294.f}, {204.f, 30.f}),
      saveBtn({28.f, 332.f}, {98.f, 30.f}),
      loadBtn({134.f, 332.f}, {98.f, 30.f}),
      clearHazardsBtn({28.f, 370.f}, {204.f, 30.f}) {
    window.setFramerateLimit(60);
    fontLoaded = font.openFromFile("assets/fonts/ui.ttf");
    const sf::Vector2f pos = simulation.getPosition();
    logger.log("SESSION_INIT", pos.x, pos.y, simulation.getCurrentSegment());
}

void App::run() {
    while (window.isOpen()) {
        const float dt = clock.restart().asSeconds();
        handleEvents();
        update(dt);
        if (bootTimer < bootDuration) {
            renderStartup();
        } else {
            render();
        }
    }
}

void App::drawLogo(sf::Vector2f center, float scale) {
    sf::ConvexShape shield(6);
    shield.setPoint(0, {0.f, -18.f * scale});
    shield.setPoint(1, {15.f * scale, -10.f * scale});
    shield.setPoint(2, {13.f * scale, 7.f * scale});
    shield.setPoint(3, {0.f, 18.f * scale});
    shield.setPoint(4, {-13.f * scale, 7.f * scale});
    shield.setPoint(5, {-15.f * scale, -10.f * scale});
    shield.setPosition(center);
    shield.setFillColor(sf::Color(15, 23, 42));
    shield.setOutlineThickness(2.f * scale);
    shield.setOutlineColor(sf::Color(56, 189, 248));
    window.draw(shield);

    sf::ConvexShape chevron(4);
    chevron.setPoint(0, {0.f, -10.f * scale});
    chevron.setPoint(1, {8.f * scale, 8.f * scale});
    chevron.setPoint(2, {0.f, 3.f * scale});
    chevron.setPoint(3, {-8.f * scale, 8.f * scale});
    chevron.setPosition(center);
    chevron.setFillColor(sf::Color(56, 189, 248));
    window.draw(chevron);
}

void App::renderStartup() {
    window.clear(sf::Color(9, 13, 20));
    const sf::Vector2f mid{550.f, 290.f};

    for (float r : {70.f, 125.f, 180.f}) {
        sf::CircleShape ring(r);
        ring.setOrigin({r, r});
        ring.setPosition(mid);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(1.f);
        ring.setOutlineColor(sf::Color(56, 189, 248, 55));
        window.draw(ring);
    }

    const float sweepAngle = bootTimer * 4.2f;
    sf::RectangleShape beam({180.f, 2.5f});
    beam.setOrigin({0.f, 1.25f});
    beam.setPosition(mid);
    beam.setRotation(sf::radians(sweepAngle));
    beam.setFillColor(sf::Color(56, 189, 248, 190));
    window.draw(beam);

    drawLogo(mid, 2.3f);

    const float pct = std::min(1.f, bootTimer / bootDuration);
    sf::RectangleShape barBg({340.f, 8.f});
    barBg.setOrigin({170.f, 4.f});
    barBg.setPosition({550.f, 520.f});
    barBg.setFillColor(sf::Color(30, 41, 59));
    window.draw(barBg);

    sf::RectangleShape barFill({340.f * pct, 8.f});
    barFill.setPosition({380.f, 516.f});
    barFill.setFillColor(sf::Color(56, 189, 248));
    window.draw(barFill);

    if (fontLoaded) {
        sf::Text brand(font, "VANGUARD", 32);
        brand.setFillColor(sf::Color(226, 232, 240));
        const sf::FloatRect b = brand.getLocalBounds();
        brand.setOrigin({b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f});
        brand.setPosition({550.f, 462.f});
        window.draw(brand);

        sf::Text sub(font, "BOOTING TACTICAL AIR-CORRIDOR SIMULATOR...", 12);
        sub.setFillColor(sf::Color(125, 211, 252));
        const sf::FloatRect sb = sub.getLocalBounds();
        sub.setOrigin({sb.position.x + sb.size.x * 0.5f, sb.position.y + sb.size.y * 0.5f});
        sub.setPosition({550.f, 495.f});
        window.draw(sub);
    }

    window.display();
}

void App::triggerStart() {
    simulation.start();
    const sf::Vector2f pos = simulation.getPosition();
    logger.log("START", pos.x, pos.y, simulation.getCurrentSegment());
    lastState = simulation.getState();
    lastSegment = simulation.getCurrentSegment();
}

void App::triggerPause() {
    if (simulation.getState() == SimState::Running) {
        simulation.pause();
        const sf::Vector2f pos = simulation.getPosition();
        logger.log("PAUSE", pos.x, pos.y, simulation.getCurrentSegment());
        lastState = simulation.getState();
    }
}

void App::triggerReset() {
    simulation.reset();
    activeAlertZone.clear();
    alarmTimer = 0.f;
    const sf::Vector2f pos = simulation.getPosition();
    logger.log("RESET", pos.x, pos.y, simulation.getCurrentSegment());
    lastState = simulation.getState();
    lastSegment = simulation.getCurrentSegment();
}

void App::setSpeed(float multiplier, const std::string& tag) {
    simulation.setSpeedMultiplier(multiplier);
    const sf::Vector2f pos = simulation.getPosition();
    logger.log(tag, pos.x, pos.y, simulation.getCurrentSegment());
}

void App::resetDefaultRoute() {
    map.restoreDefaultRoute();
    simulation.setRoute(map.getWaypoints(), true);
    activeAlertZone.clear();
    alarmTimer = 0.f;
    const sf::Vector2f pos = simulation.getPosition();
    logger.log("ROUTE_DEFAULT", pos.x, pos.y, simulation.getCurrentSegment());
    lastState = simulation.getState();
    lastSegment = simulation.getCurrentSegment();
    noticeText = "Default sectors restored";
    noticeTimer = 2.5f;
}

void App::handleEvents() {
    while (const auto event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window.close();
        } else if (bootTimer < bootDuration) {
            if (event->is<sf::Event::MouseButtonPressed>() || event->is<sf::Event::KeyPressed>()) {
                bootTimer = bootDuration;
            }
        } else if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
            const sf::Vector2f worldPos = window.mapPixelToCoords(mouse->position);
            if (mouse->button == sf::Mouse::Button::Left) {
                handleLeftClick(worldPos);
            } else if (mouse->button == sf::Mouse::Button::Right) {
                handleRightClick(worldPos);
            }
        } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Space) {
                if (simulation.getState() == SimState::Running) {
                    triggerPause();
                } else {
                    triggerStart();
                }
            } else if (key->code == sf::Keyboard::Key::R) {
                triggerReset();
            } else if (key->code == sf::Keyboard::Key::C) {
                resetDefaultRoute();
            } else if (key->code == sf::Keyboard::Key::Num1) {
                setSpeed(0.5f, "SPEED_0.5X");
            } else if (key->code == sf::Keyboard::Key::Num2) {
                setSpeed(1.0f, "SPEED_1X");
            } else if (key->code == sf::Keyboard::Key::Num3) {
                setSpeed(2.0f, "SPEED_2X");
            }
        }
    }
}

void App::handleLeftClick(sf::Vector2f mousePos) {
    if (startBtn.contains(mousePos)) {
        triggerStart();
    } else if (pauseBtn.contains(mousePos)) {
        triggerPause();
    } else if (resetBtn.contains(mousePos)) {
        triggerReset();
    } else if (speedHalfBtn.contains(mousePos)) {
        setSpeed(0.5f, "SPEED_0.5X");
    } else if (speedOneBtn.contains(mousePos)) {
        setSpeed(1.0f, "SPEED_1X");
    } else if (speedTwoBtn.contains(mousePos)) {
        setSpeed(2.0f, "SPEED_2X");
    } else if (defaultRouteBtn.contains(mousePos)) {
        resetDefaultRoute();
    } else if (saveBtn.contains(mousePos)) {
        const bool ok = map.saveScenario("data/scenarios/mission.txt");
        noticeText = ok ? "Saved mission.txt" : "Save failed";
        noticeTimer = 2.5f;
        if (ok) {
            const sf::Vector2f p = simulation.getPosition();
            logger.log("SCENARIO_SAVED", p.x, p.y, simulation.getCurrentSegment());
        }
    } else if (loadBtn.contains(mousePos)) {
        const bool ok = map.loadScenario("data/scenarios/mission.txt");
        noticeText = ok ? "Loaded mission.txt" : "No saved mission";
        noticeTimer = 2.5f;
        if (ok) {
            simulation.setRoute(map.getWaypoints(), true);
            activeAlertZone.clear();
            lastState = simulation.getState();
            lastSegment = simulation.getCurrentSegment();
            const sf::Vector2f p = simulation.getPosition();
            logger.log("SCENARIO_LOADED", p.x, p.y, simulation.getCurrentSegment());
        }
    } else if (clearHazardsBtn.contains(mousePos)) {
        map.clearHazards();
        activeAlertZone.clear();
        noticeText = "All NFZ cleared";
        noticeTimer = 2.5f;
        const sf::Vector2f p = simulation.getPosition();
        logger.log("HAZARDS_CLEARED", p.x, p.y, simulation.getCurrentSegment());
    } else if (map.contains(mousePos)) {
        map.addWaypoint(mousePos);
        simulation.setRoute(map.getWaypoints(), false);
        logger.log("WAYPOINT_ADDED", mousePos.x, mousePos.y, map.getWaypoints().size() - 1);
    }
}

void App::handleRightClick(sf::Vector2f mousePos) {
    if (map.contains(mousePos)) {
        map.addHazardZone(mousePos, 46.f);
        logger.log("HAZARD_ADDED", mousePos.x, mousePos.y, map.getHazards().size());
        noticeText = "Added OUTPOST-" + std::to_string(map.getHazards().size());
        noticeTimer = 2.5f;
    }
}

void App::update(float dt) {
    animClock += dt;
    if (bootTimer < bootDuration) {
        bootTimer += dt;
        return;
    }
    if (noticeTimer > 0.f) {
        noticeTimer = std::max(0.f, noticeTimer - dt);
    }

    simulation.update(dt);

    const size_t seg = simulation.getCurrentSegment();
    const SimState st = simulation.getState();
    const sf::Vector2f pos = simulation.getPosition();
    const std::string zoneName = map.getHazardNameAt(pos);

    if (!zoneName.empty() && activeAlertZone != zoneName) {
        logger.log("HIGH_ALERT_" + zoneName, pos.x, pos.y, seg);
        alarmTimer = 0.f;
        alarmHighTone = true;
    } else if (zoneName.empty() && !activeAlertZone.empty()) {
        logger.log("CLEAR_ZONE", pos.x, pos.y, seg);
    }
    activeAlertZone = zoneName;

    if (!activeAlertZone.empty()) {
        alarmTimer -= dt;
        if (alarmTimer <= 0.f) {
            playDangerBeep(alarmHighTone ? 920UL : 640UL, 125UL);
            alarmHighTone = !alarmHighTone;
            alarmTimer = 0.34f;
        }
    }

    if (seg != lastSegment && st == SimState::Running) {
        logger.log("WAYPOINT_REACHED", pos.x, pos.y, seg);
        lastSegment = seg;
    }
    if (st == SimState::Finished && lastState != SimState::Finished) {
        logger.log("FINISHED", pos.x, pos.y, seg);
    }
    lastState = st;
}

void App::render() {
    window.clear(sf::Color(12, 16, 23));

    const bool inHazard = !activeAlertZone.empty();
    const float flash = 0.5f + 0.5f * std::sin(animClock * 9.f);

    sf::RectangleShape topBar({1100.f, 56.f});
    topBar.setFillColor(sf::Color(20, 26, 36));
    window.draw(topBar);

    drawLogo({32.f, 28.f}, 0.95f);

    sf::RectangleShape topAccent({1100.f, 2.5f});
    topAccent.setPosition({0.f, 56.f});
    topAccent.setFillColor(inHazard ? sf::Color(244, 63, 94) : sf::Color(56, 189, 248, 130));
    window.draw(topAccent);

    sf::RectangleShape sidePanel({236.f, 540.f});
    sidePanel.setPosition({12.f, 76.f});
    sidePanel.setFillColor(sf::Color(20, 26, 36));
    sidePanel.setOutlineThickness(1.f);
    sidePanel.setOutlineColor(sf::Color(48, 62, 82));
    window.draw(sidePanel);

    auto drawButton = [&](const sf::FloatRect& rect, sf::Color fill, const std::string& label, int fontSize = 13) {
        sf::RectangleShape btn(rect.size);
        btn.setPosition(rect.position);
        btn.setFillColor(fill);
        btn.setOutlineThickness(1.f);
        btn.setOutlineColor(sf::Color(255, 255, 255, 50));
        window.draw(btn);

        if (fontLoaded) {
            sf::Text text(font, label, fontSize);
            text.setFillColor(sf::Color::White);
            const sf::FloatRect bounds = text.getLocalBounds();
            text.setOrigin({bounds.position.x + bounds.size.x * 0.5f,
                            bounds.position.y + bounds.size.y * 0.5f});
            text.setPosition({rect.position.x + rect.size.x * 0.5f,
                              rect.position.y + rect.size.y * 0.5f});
            window.draw(text);
        }
    };

    drawButton(startBtn, sf::Color(22, 163, 74), "Start / Resume", 14);
    drawButton(pauseBtn, sf::Color(217, 119, 6), "Pause", 14);
    drawButton(resetBtn, sf::Color(71, 85, 105), "Reset", 14);

    const float mult = simulation.getSpeedMultiplier();
    const sf::Color activeBlue(2, 132, 199);
    const sf::Color idleSlate(45, 55, 72);
    drawButton(speedHalfBtn, std::fabs(mult - 0.5f) < 0.05f ? activeBlue : idleSlate, "0.5x");
    drawButton(speedOneBtn, std::fabs(mult - 1.0f) < 0.05f ? activeBlue : idleSlate, "1x");
    drawButton(speedTwoBtn, std::fabs(mult - 2.0f) < 0.05f ? activeBlue : idleSlate, "2x");
    drawButton(defaultRouteBtn, sf::Color(51, 65, 85), "Default Route (C)");
    drawButton(saveBtn, sf::Color(30, 64, 175), "Save Route");
    drawButton(loadBtn, sf::Color(55, 48, 163), "Load Route");
    drawButton(clearHazardsBtn, sf::Color(153, 27, 27), "Clear NFZ Zones");

    sf::RectangleShape telemetryBox({204.f, 152.f});
    telemetryBox.setPosition({28.f, 412.f});
    telemetryBox.setFillColor(sf::Color(14, 19, 28));
    telemetryBox.setOutlineThickness(1.f);
    telemetryBox.setOutlineColor(inHazard ? sf::Color(244, 63, 94) : sf::Color(48, 62, 82));
    window.draw(telemetryBox);

    sf::RectangleShape statusBar({1100.f, 44.f});
    statusBar.setPosition({0.f, 636.f});
    statusBar.setFillColor(sf::Color(20, 26, 36));
    window.draw(statusBar);

    map.draw(window, fontLoaded ? &font : nullptr, simulation.getCurrentSegment(), simulation.getPosition(), inHazard, animClock);
    simulation.draw(window);

    if (inHazard) {
        sf::RectangleShape alertOverlay({816.f, 540.f});
        alertOverlay.setPosition({260.f, 76.f});
        alertOverlay.setFillColor(sf::Color(220, 38, 38, static_cast<std::uint8_t>(18.f + flash * 32.f)));
        alertOverlay.setOutlineThickness(3.f);
        alertOverlay.setOutlineColor(sf::Color(248, 113, 113, static_cast<std::uint8_t>(140.f + flash * 115.f)));
        window.draw(alertOverlay);

        sf::RectangleShape banner({520.f, 38.f});
        banner.setPosition({408.f, 88.f});
        banner.setFillColor(sf::Color(153, 27, 27, static_cast<std::uint8_t>(195.f + flash * 55.f)));
        banner.setOutlineThickness(1.5f);
        banner.setOutlineColor(sf::Color(254, 202, 202));
        window.draw(banner);

        if (fontLoaded) {
            sf::Text alertTxt(font, "HIGH SECURITY ALERT  |  BREACH: " + activeAlertZone, 14);
            alertTxt.setFillColor(sf::Color::White);
            const sf::FloatRect b = alertTxt.getLocalBounds();
            alertTxt.setOrigin({b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f});
            alertTxt.setPosition({668.f, 107.f});
            window.draw(alertTxt);
        }
    }

    if (fontLoaded) {
        sf::Text title(font, "VANGUARD  |  2D Tactical Air-Corridor Simulator", 18);
        title.setFillColor(sf::Color(226, 232, 240));
        title.setPosition({58.f, 16.f});
        window.draw(title);

        sf::Text tip(font, "L-Click: Waypoint  |  R-Click: Restricted Zone", 13);
        tip.setFillColor(sf::Color(125, 211, 252));
        tip.setPosition({760.f, 20.f});
        window.draw(tip);

        sf::Text controlsLbl(font, "MISSION CONTROLS", 12);
        controlsLbl.setFillColor(sf::Color(148, 163, 184));
        controlsLbl.setPosition({28.f, 88.f});
        window.draw(controlsLbl);

        sf::Text speedLbl(font, "PLAYBACK SPEED", 12);
        speedLbl.setFillColor(sf::Color(148, 163, 184));
        speedLbl.setPosition({28.f, 234.f});
        window.draw(speedLbl);

        const float totalDist = map.getTotalDistance();
        const float doneDist = std::min(simulation.getDistanceTraveled(), totalDist);
        const float pct = totalDist > 0.1f ? (doneDist / totalDist) * 100.f : 0.f;
        const float remDist = std::max(0.f, totalDist - doneDist);
        const float eta = simulation.getEffectiveSpeed() > 0.1f ? remDist / simulation.getEffectiveSpeed() : 0.f;

        std::string teleText =
            "LIVE TELEMETRY\n"
            "Dist: " + std::to_string(static_cast<int>(std::round(doneDist))) +
            " / " + std::to_string(static_cast<int>(std::round(totalDist))) + " px\n" +
            "Progress: " + formatOneDecimal(pct) + " %\n" +
            "Heading: " + std::to_string(static_cast<int>(std::round(simulation.getHeadingDegrees()))) + " deg\n" +
            "ETA: " + formatOneDecimal(eta) + " s\n" +
            "Sector: " + (inHazard ? activeAlertZone : "SAFE CORRIDOR");

        sf::Text telemetry(font, teleText, 13);
        telemetry.setFillColor(inHazard ? sf::Color(254, 202, 202) : sf::Color(203, 213, 225));
        telemetry.setPosition({38.f, 422.f});
        window.draw(telemetry);

        const std::string footerNote = (noticeTimer > 0.f && !noticeText.empty())
            ? noticeText
            : "Keys: Space | R | C | 1-3";
        sf::Text hint(font, footerNote, 12);
        hint.setFillColor(noticeTimer > 0.f ? sf::Color(52, 211, 153) : sf::Color(148, 163, 184));
        hint.setPosition({28.f, 578.f});
        window.draw(hint);

        const sf::Vector2f pos = simulation.getPosition();
        const int totalSegments = static_cast<int>(map.getWaypoints().size()) - 1;
        const std::string statusText =
            "Status: " + stateToText(simulation.getState()) +
            "   |   Seg: " + std::to_string(simulation.getCurrentSegment()) +
            "/" + std::to_string(totalSegments < 0 ? 0 : totalSegments) +
            "   |   Speed: " + formatOneDecimal(mult) + "x" +
            "   |   Restricted: " + std::to_string(map.getHazards().size()) +
            "   |   Pos: (" + std::to_string(static_cast<int>(std::round(pos.x))) +
            ", " + std::to_string(static_cast<int>(std::round(pos.y))) + ")";

        sf::Text status(font, statusText, 14);
        status.setFillColor(sf::Color(203, 213, 225));
        status.setPosition({20.f, 648.f});
        window.draw(status);
    }

    window.display();
}

