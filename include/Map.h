#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

struct HazardZone {
    sf::Vector2f center;
    float radius = 48.f;
    std::string name = "SECTOR-NFZ";
    int kind = 0;
};

struct CivilZone {
    sf::Vector2f center;
    std::string name;
    int kind = 0;
};

class Map {
public:
    Map();
    void draw(sf::RenderWindow& window, const sf::Font* font, size_t activeSegment, sf::Vector2f markerPos, bool inHazard, float animTime) const;

    bool contains(sf::Vector2f point) const;
    void addWaypoint(sf::Vector2f point);
    void addHazardZone(sf::Vector2f center, float radius = 46.f);
    void clearHazards();
    void restoreDefaultRoute();

    int findHazardIndex(sf::Vector2f point) const;
    bool isInsideHazard(sf::Vector2f point) const;
    std::string getHazardNameAt(sf::Vector2f point) const;

    bool saveScenario(const std::string& path) const;
    bool loadScenario(const std::string& path);

    const std::vector<sf::Vector2f>& getWaypoints() const;
    const std::vector<HazardZone>& getHazards() const;
    float getTotalDistance() const;

private:
    sf::FloatRect area;
    std::vector<sf::Vector2f> defaultWaypoints;
    std::vector<sf::Vector2f> waypoints;
    std::vector<HazardZone> hazards;
    std::vector<CivilZone> civilZones;

    void setupDefaultZones();
};
