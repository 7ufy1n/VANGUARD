#include "Map.h"
#include <cmath>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>

Map::Map()
    : area({260.f, 76.f}, {816.f, 540.f}) {
    defaultWaypoints = {
        {320.f, 540.f},
        {470.f, 430.f},
        {610.f, 470.f},
        {760.f, 290.f},
        {930.f, 240.f},
        {1010.f, 145.f}
    };
    waypoints = defaultWaypoints;
    setupDefaultZones();
}

void Map::setupDefaultZones() {
    hazards = {
        {{690.f, 382.f}, 50.f, "IRONWALL BASE", 0},
        {{505.f, 245.f}, 48.f, "CORE-7 REACTOR", 1},
        {{875.f, 425.f}, 46.f, "APEX RADAR SITE", 2}
    };
    civilZones = {
        {{365.f, 185.f}, "SOLAR VALLEY", 0},
        {{425.f, 525.f}, "HARBOR DISTRICT", 1},
        {{935.f, 150.f}, "NORTH DEPOT", 2}
    };
}

bool Map::contains(sf::Vector2f point) const {
    return area.contains(point);
}

void Map::addWaypoint(sf::Vector2f point) {
    if (area.contains(point)) {
        waypoints.push_back(point);
    }
}

void Map::addHazardZone(sf::Vector2f center, float radius) {
    if (area.contains(center)) {
        const std::string label = "OUTPOST-" + std::to_string(hazards.size() + 1);
        hazards.push_back({center, radius, label, 0});
    }
}

void Map::clearHazards() {
    hazards.clear();
}

void Map::restoreDefaultRoute() {
    waypoints = defaultWaypoints;
    setupDefaultZones();
}

int Map::findHazardIndex(sf::Vector2f point) const {
    for (size_t i = 0; i < hazards.size(); ++i) {
        const float dx = point.x - hazards[i].center.x;
        const float dy = point.y - hazards[i].center.y;
        if (dx * dx + dy * dy <= hazards[i].radius * hazards[i].radius) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool Map::isInsideHazard(sf::Vector2f point) const {
    return findHazardIndex(point) >= 0;
}

std::string Map::getHazardNameAt(sf::Vector2f point) const {
    const int idx = findHazardIndex(point);
    return idx >= 0 ? hazards[static_cast<size_t>(idx)].name : "";
}

bool Map::saveScenario(const std::string& path) const {
    std::ofstream out(path);
    if (!out.is_open()) {
        return false;
    }
    for (const auto& wp : waypoints) {
        out << "W " << wp.x << ' ' << wp.y << '\n';
    }
    for (const auto& hz : hazards) {
        std::string safeName = hz.name;
        for (char& ch : safeName) {
            if (ch == ' ') {
                ch = '_';
            }
        }
        out << "Z " << hz.center.x << ' ' << hz.center.y << ' '
            << hz.radius << ' ' << hz.kind << ' ' << safeName << '\n';
    }
    return true;
}

bool Map::loadScenario(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        return false;
    }
    std::vector<sf::Vector2f> loadedWp;
    std::vector<HazardZone> loadedHz;
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream iss(line);
        char type = 0;
        if (!(iss >> type)) {
            continue;
        }
        if (type == 'W') {
            float x = 0.f, y = 0.f;
            if (iss >> x >> y) {
                loadedWp.push_back({x, y});
            }
        } else if (type == 'Z') {
            float x = 0.f, y = 0.f, r = 46.f;
            int kind = 0;
            std::string rawName = "SECTOR-NFZ";
            if (iss >> x >> y >> r) {
                if (iss >> kind >> rawName) {
                    for (char& ch : rawName) {
                        if (ch == '_') {
                            ch = ' ';
                        }
                    }
                }
                loadedHz.push_back({{x, y}, r, rawName, kind});
            }
        }
    }
    if (loadedWp.size() < 2) {
        return false;
    }
    waypoints = loadedWp;
    hazards = loadedHz;
    return true;
}

const std::vector<sf::Vector2f>& Map::getWaypoints() const {
    return waypoints;
}

const std::vector<HazardZone>& Map::getHazards() const {
    return hazards;
}

float Map::getTotalDistance() const {
    float total = 0.f;
    for (size_t i = 0; i + 1 < waypoints.size(); ++i) {
        const sf::Vector2f d = waypoints[i + 1] - waypoints[i];
        total += std::sqrt(d.x * d.x + d.y * d.y);
    }
    return total;
}

void Map::draw(sf::RenderWindow& window, const sf::Font* font, size_t activeSegment, sf::Vector2f markerPos, bool inHazard, float animTime) const {
    sf::RectangleShape mapBg(area.size);
    mapBg.setPosition(area.position);
    mapBg.setFillColor(sf::Color(14, 20, 30));
    mapBg.setOutlineThickness(inHazard ? 2.5f : 1.5f);
    mapBg.setOutlineColor(inHazard ? sf::Color(244, 63, 94) : sf::Color(55, 72, 98));
    window.draw(mapBg);

    const float step = 40.f;
    for (float x = area.position.x + step; x < area.position.x + area.size.x; x += step) {
        const bool major = static_cast<int>(x - area.position.x) % 120 == 0;
        const sf::Color col = major ? sf::Color(38, 52, 72) : sf::Color(24, 33, 46);
        sf::Vertex line[2] = {
            {{x, area.position.y}, col},
            {{x, area.position.y + area.size.y}, col}
        };
        window.draw(line, 2, sf::PrimitiveType::Lines);
    }
    for (float y = area.position.y + step; y < area.position.y + area.size.y; y += step) {
        const bool major = static_cast<int>(y - area.position.y) % 120 == 0;
        const sf::Color col = major ? sf::Color(38, 52, 72) : sf::Color(24, 33, 46);
        sf::Vertex line[2] = {
            {{area.position.x, y}, col},
            {{area.position.x + area.size.x, y}, col}
        };
        window.draw(line, 2, sf::PrimitiveType::Lines);
    }

    for (const auto& cz : civilZones) {
        const sf::Vector2f c = cz.center;
        if (cz.kind == 0) {
            for (int r = -1; r <= 1; ++r) {
                sf::RectangleShape panel({44.f, 7.f});
                panel.setOrigin({22.f, 3.5f});
                panel.setPosition({c.x, c.y + static_cast<float>(r) * 11.f});
                panel.setFillColor(sf::Color(45, 85, 110, 150));
                panel.setOutlineThickness(1.f);
                panel.setOutlineColor(sf::Color(100, 160, 190, 140));
                window.draw(panel);
            }
        } else if (cz.kind == 1) {
            for (int k = 0; k < 2; ++k) {
                sf::RectangleShape dock({20.f, 26.f});
                dock.setPosition({c.x - 24.f + static_cast<float>(k) * 26.f, c.y - 12.f});
                dock.setFillColor(sf::Color(55, 72, 92, 165));
                dock.setOutlineThickness(1.f);
                dock.setOutlineColor(sf::Color(125, 148, 175, 140));
                window.draw(dock);
            }
        } else {
            sf::RectangleShape yard({50.f, 24.f});
            yard.setOrigin({25.f, 12.f});
            yard.setPosition(c);
            yard.setFillColor(sf::Color(52, 68, 88, 155));
            yard.setOutlineThickness(1.f);
            yard.setOutlineColor(sf::Color(125, 148, 175, 135));
            window.draw(yard);
        }

        if (font != nullptr) {
            sf::Text cTag(*font, "CIVIL", 9);
            cTag.setFillColor(sf::Color(134, 239, 172, 185));
            cTag.setPosition({c.x - 14.f, c.y - 32.f});
            window.draw(cTag);

            sf::Text cName(*font, cz.name, 10);
            cName.setFillColor(sf::Color(148, 163, 184, 210));
            cName.setPosition({c.x - 36.f, c.y + 18.f});
            window.draw(cName);
        }
    }

    const float pulse = 0.5f + 0.5f * std::sin(animTime * 6.f);
    for (const auto& hz : hazards) {
        const sf::Vector2f c = hz.center;
        const float dx = markerPos.x - c.x;
        const float dy = markerPos.y - c.y;
        const bool breached = (dx * dx + dy * dy <= hz.radius * hz.radius);

        sf::CircleShape zoneCircle(hz.radius);
        zoneCircle.setOrigin({hz.radius, hz.radius});
        zoneCircle.setPosition(c);
        const auto fillAlpha = static_cast<std::uint8_t>(breached ? (65.f + pulse * 55.f) : 34.f);
        zoneCircle.setFillColor(sf::Color(220, 38, 38, fillAlpha));
        zoneCircle.setOutlineThickness(breached ? 2.5f : 1.5f);
        zoneCircle.setOutlineColor(sf::Color(248, 113, 113, breached ? 250 : 185));
        window.draw(zoneCircle);

        if (hz.kind == 0) {
            sf::RectangleShape wall({38.f, 28.f});
            wall.setOrigin({19.f, 14.f});
            wall.setPosition(c);
            wall.setFillColor(sf::Color(68, 36, 42, 220));
            wall.setOutlineThickness(1.5f);
            wall.setOutlineColor(sf::Color(252, 165, 165, 220));
window.draw(wall);
sf::CircleShape pad(8.f);
pad.setOrigin({8.f, 8.f});
pad.setPosition(c);
pad.setFillColor(sf::Color::Transparent);
pad.setOutlineThickness(1.2f);
pad.setOutlineColor(sf::Color(254, 202, 202));
window.draw(pad);
} else if (hz.kind == 1) {
sf::CircleShape dome(14.f);
dome.setOrigin({14.f, 14.f});
dome.setPosition({c.x - 6.f, c.y + 2.f});
dome.setFillColor(sf::Color(82, 42, 46, 225));
dome.setOutlineThickness(1.5f);
dome.setOutlineColor(sf::Color(252, 165, 165, 220));
window.draw(dome);
sf::CircleShape tower(8.f);
tower.setOrigin({8.f, 8.f});
tower.setPosition({c.x + 14.f, c.y - 4.f});
tower.setFillColor(sf::Color(92, 48, 52, 225));
tower.setOutlineThickness(1.2f);
tower.setOutlineColor(sf::Color(252, 165, 165, 200));
window.draw(tower);
} else {
sf::CircleShape dish(13.f, 6);
dish.setOrigin({13.f, 13.f});
dish.setPosition(c);
dish.setFillColor(sf::Color(74, 38, 48, 225));
dish.setOutlineThickness(1.5f);
dish.setOutlineColor(sf::Color(252, 165, 165, 220));
window.draw(dish);
sf::CircleShape core(4.f);
core.setOrigin({4.f, 4.f});
core.setPosition(c);
core.setFillColor(sf::Color(248, 113, 113));
window.draw(core);
}
if (font != nullptr) {
sf::RectangleShape badge({52.f, 14.f});
badge.setOrigin({26.f, 7.f});
badge.setPosition({c.x, c.y - hz.radius - 9.f});
badge.setFillColor(sf::Color(185, 28, 28, breached ? 250 : 210));
window.draw(badge);
sf::Text dText(*font, "DANGER", 9);
dText.setFillColor(sf::Color::White);
dText.setPosition({c.x - 19.f, c.y - hz.radius - 15.f});
window.draw(dText);
sf::Text zName(*font, hz.name, 10);
zName.setFillColor(sf::Color(254, 202, 202));
zName.setPosition({c.x - 38.f, c.y + hz.radius + 3.f});
window.draw(zName);
}
}
auto drawThickSegment = [&](sf::Vector2f a, sf::Vector2f b, float thickness, sf::Color color) {
const sf::Vector2f diff = b - a;
const float len = std::sqrt(diff.x * diff.x + diff.y * diff.y);
if (len < 0.5f) {
return;
}
sf::RectangleShape bar({len, thickness});
bar.setOrigin({0.f, thickness * 0.5f});
bar.setPosition(a);
bar.setRotation(sf::radians(std::atan2(diff.y, diff.x)));
bar.setFillColor(color);
window.draw(bar);
};
for (size_t i = 0; i + 1 < waypoints.size(); ++i) {
drawThickSegment(waypoints[i], waypoints[i + 1], 2.5f, sf::Color(56, 189, 248, 120));
}
for (size_t i = 0; i < activeSegment && i + 1 < waypoints.size(); ++i) {
drawThickSegment(waypoints[i], waypoints[i + 1], 3.5f, sf::Color(52, 211, 153));
}
if (activeSegment + 1 < waypoints.size()) {
drawThickSegment(waypoints[activeSegment], markerPos, 3.5f, sf::Color(52, 211, 153));
}
for (size_t i = 0; i < waypoints.size(); ++i) {
const bool isStart = (i == 0);
const bool isGoal = (i + 1 == waypoints.size() && waypoints.size() > 1);
const float radius = (isStart || isGoal) ? 8.5f : 5.5f;
if (i == activeSegment + 1) {
sf::CircleShape lockRing(13.f);
lockRing.setOrigin({13.f, 13.f});
lockRing.setPosition(waypoints[i]);
lockRing.setFillColor(sf::Color::Transparent);
lockRing.setOutlineThickness(1.2f);
lockRing.setOutlineColor(sf::Color(56, 189, 248, 180));
window.draw(lockRing);
}
sf::CircleShape dot(radius);
dot.setOrigin({radius, radius});
dot.setPosition(waypoints[i]);
dot.setOutlineThickness(1.5f);
dot.setOutlineColor(sf::Color(15, 23, 42));
if (isStart) {
dot.setFillColor(sf::Color(34, 197, 94));
} else if (isGoal) {
dot.setFillColor(sf::Color(244, 63, 94));
} else if (i <= activeSegment) {
dot.setFillColor(sf::Color(52, 211, 153));
} else {
dot.setFillColor(sf::Color(125, 211, 252));
}
window.draw(dot);
if (font != nullptr) {
std::string tag = isStart ? "START" : (isGoal ? "GOAL" : ("W" + std::to_string(i)));
sf::Text label(*font, tag, 11);
label.setFillColor(sf::Color(203, 213, 225, 215));
label.setPosition({waypoints[i].x + 10.f, waypoints[i].y - 16.f});
window.draw(label);
}
}
const float cLen = 16.f;
const sf::Color cCol = inHazard ? sf::Color(244, 63, 94) : sf::Color(56, 189, 248, 220);
const float x0 = area.position.x, y0 = area.position.y;
const float x1 = x0 + area.size.x, y1 = y0 + area.size.y;
drawThickSegment({x0, y0}, {x0 + cLen, y0}, 2.5f, cCol);
drawThickSegment({x0, y0}, {x0, y0 + cLen}, 2.5f, cCol);
drawThickSegment({x1 - cLen, y0}, {x1, y0}, 2.5f, cCol);
drawThickSegment({x1, y0}, {x1, y0 + cLen}, 2.5f, cCol);
drawThickSegment({x0, y1}, {x0 + cLen, y1}, 2.5f, cCol);
drawThickSegment({x0, y1 - cLen}, {x0, y1}, 2.5f, cCol);
drawThickSegment({x1 - cLen, y1}, {x1, y1}, 2.5f, cCol);
drawThickSegment({x1, y1 - cLen}, {x1, y1}, 2.5f, cCol);
}
