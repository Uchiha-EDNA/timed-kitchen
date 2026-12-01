#ifndef KITCHEN_LAYOUT_H
#define KITCHEN_LAYOUT_H

#include <string>
#include <vector>

namespace kitchen {

// Coordinates are native image pixels, with the origin at the bottom left.
struct Point {
    float x = 0;
    float y = 0;
    Point() = default;
    Point(float px, float py) : x(px), y(py) {}
};

struct Box {
    float x = 0;
    float y = 0;
    float width = 0;
    float height = 0;
};

struct Station {
    std::string id;
    std::string label;
    std::string kind;
    std::string sourceIngredient;  // Map metadata for IngredientSource only.
    Box bounds;
    std::vector<Point> outline;  // Visual tabletop polygon; not collision.
    Point interaction;
    Point facing;
};

class KitchenLayout {
public:
    bool parse(const std::string& json, std::string& error);
    bool canStand(Point position, float radius) const;
    Point move(Point position, Point direction, float speed, float dt,
               float radius) const;
    int findStation(Point position, Point facing, float range) const;

    float width = 0;
    float height = 0;
    float playerRadius = 18;
    float playerSpeed = 260;
    Point spawn;
    std::vector<Point> floor;
    std::vector<Box> obstacles;
    std::vector<Station> stations;
};

}  // namespace kitchen
#endif
