#include "KitchenLayout.h"
#include "external/json/document.h"

#include <cmath>
#include <set>

namespace kitchen {
namespace {
float cross(Point a, Point b, Point c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}
float squaredDistance(Point a, Point b) {
    const float dx = a.x - b.x, dy = a.y - b.y;
    return dx * dx + dy * dy;
}
float clamp(float value, float low, float high) {
    return value < low ? low : (value > high ? high : value);
}
bool pair(const rapidjson::Value& value) {
    return value.IsArray() && value.Size() == 2 &&
           value[0].IsNumber() && value[1].IsNumber();
}
bool rectangle(const rapidjson::Value& value) {
    if (!value.IsArray() || value.Size() != 4) return false;
    for (rapidjson::SizeType i = 0; i < 4; ++i)
        if (!value[i].IsNumber()) return false;
    return value[2].GetFloat() > 0 && value[3].GetFloat() > 0;
}
}  // namespace

bool KitchenLayout::parse(const std::string& json, std::string& error) {
    error.clear();
    rapidjson::Document document;
    document.Parse(json.c_str());
    auto fail = [&error](const char* message) { error = message; return false; };
    if (document.HasParseError() || !document.IsObject())
        return fail("Layout is not valid JSON.");
    if (!document.HasMember("image_size") || !pair(document["image_size"]) ||
        !document.HasMember("spawn") || !pair(document["spawn"]) ||
        !document.HasMember("floor") || !document["floor"].IsArray() ||
        document["floor"].Size() < 3 || !document.HasMember("obstacles") ||
        !document["obstacles"].IsArray() || !document.HasMember("stations") ||
        !document["stations"].IsArray())
        return fail("Layout fields are missing or have the wrong type.");

    KitchenLayout next;
    next.width = document["image_size"][0].GetFloat();
    next.height = document["image_size"][1].GetFloat();
    if (next.width <= 0 || next.height <= 0)
        return fail("Image dimensions must be positive.");
    auto point = [&next](const rapidjson::Value& p) {
        return Point(p[0].GetFloat(), next.height - p[1].GetFloat());
    };
    auto box = [&next](const rapidjson::Value& b) {
        Box result;
        result.x = b[0].GetFloat();
        result.y = next.height - b[1].GetFloat() - b[3].GetFloat();
        result.width = b[2].GetFloat();
        result.height = b[3].GetFloat();
        return result;
    };
    next.spawn = point(document["spawn"]);
    for (const auto& value : document["floor"].GetArray()) {
        if (!pair(value)) return fail("Floor points must contain x and y.");
        next.floor.push_back(point(value));
    }
    float area = 0;
    for (size_t i = 0; i < next.floor.size(); ++i) {
        const Point a = next.floor[i], b = next.floor[(i + 1) % next.floor.size()];
        area += a.x * b.y - a.y * b.x;
    }
    if (std::fabs(area) < 1) return fail("The floor polygon has zero area.");
    for (size_t i = 0; i < next.floor.size(); ++i) {
        const float turn = cross(next.floor[i], next.floor[(i + 1) % next.floor.size()],
                                 next.floor[(i + 2) % next.floor.size()]);
        if (turn * area < 0) return fail("The floor polygon must be convex.");
    }
    for (const auto& value : document["obstacles"].GetArray()) {
        if (!rectangle(value)) return fail("An obstacle has invalid bounds.");
        next.obstacles.push_back(box(value));
    }
    std::set<std::string> ids;
    for (const auto& value : document["stations"].GetArray()) {
        if (!value.IsObject() || !value.HasMember("id") || !value["id"].IsString() ||
            !value.HasMember("label") || !value["label"].IsString() ||
            !value.HasMember("kind") || !value["kind"].IsString() ||
            !value.HasMember("bounds") || !rectangle(value["bounds"]) ||
            !value.HasMember("interaction") || !pair(value["interaction"]) ||
            !value.HasMember("facing") || !pair(value["facing"]))
            return fail("A station has invalid fields.");
        Station station;
        station.id = value["id"].GetString();
        station.label = value["label"].GetString();
        station.kind = value["kind"].GetString();
        if (value.HasMember("source_ingredient")) {
            if (!value["source_ingredient"].IsString())
                return fail("source_ingredient must be a string.");
            station.sourceIngredient = value["source_ingredient"].GetString();
        }
        station.bounds = box(value["bounds"]);
        if (value.HasMember("outline")) {
            const auto& polygon = value["outline"];
            if (!polygon.IsArray() || polygon.Size() < 3)
                return fail("A station outline needs at least three points.");
            for (const auto& vertex : polygon.GetArray()) {
                if (!pair(vertex)) return fail("An outline vertex needs x and y.");
                const Point p = point(vertex);
                if (!std::isfinite(p.x) || !std::isfinite(p.y) || p.x < 0 ||
                    p.x > next.width || p.y < 0 || p.y > next.height)
                    return fail("An outline vertex is outside the image.");
                station.outline.push_back(p);
            }
            float polygonArea = 0;
            for (size_t i = 0; i < station.outline.size(); ++i) {
                const Point a = station.outline[i];
                const Point b = station.outline[(i + 1) % station.outline.size()];
                if (squaredDistance(a, b) < 0.01f)
                    return fail("An outline contains repeated adjacent points.");
                polygonArea += a.x * b.y - a.y * b.x;
            }
            if (std::fabs(polygonArea) < 1)
                return fail("A station outline has zero area.");
            for (size_t i = 0; i < station.outline.size(); ++i) {
                const float turn = cross(station.outline[i],
                    station.outline[(i + 1) % station.outline.size()],
                    station.outline[(i + 2) % station.outline.size()]);
                if (turn * polygonArea < -0.001f)
                    return fail("A station outline must be convex and ordered.");
            }
        } else {
            const auto& b = station.bounds;
            station.outline = {{b.x, b.y}, {b.x + b.width, b.y},
                {b.x + b.width, b.y + b.height}, {b.x, b.y + b.height}};
        }

        station.interaction = point(value["interaction"]);
        // Facing vectors also use image coordinates: positive y points down.
        station.facing = Point(value["facing"][0].GetFloat(), -value["facing"][1].GetFloat());
        const float length = std::sqrt(station.facing.x * station.facing.x +
                                       station.facing.y * station.facing.y);
        if (station.id.empty() || !ids.insert(station.id).second || length < 0.001f)
            return fail("Station IDs must be unique and facing must be nonzero.");
        station.facing.x /= length;
        station.facing.y /= length;
        if (!next.canStand(station.interaction, next.playerRadius))
            return fail("A station interaction point is not walkable.");
        next.stations.push_back(station);
    }
    if (!next.canStand(next.spawn, next.playerRadius))
        return fail("The player spawn point is not walkable.");
    *this = next;
    return true;
}

bool KitchenLayout::canStand(Point position, float radius) const {
    if (floor.size() < 3 || radius < 0) return false;
    float area = 0;
    for (size_t i = 0; i < floor.size(); ++i) {
        const Point a = floor[i], b = floor[(i + 1) % floor.size()];
        area += a.x * b.y - a.y * b.x;
    }
    const float sign = area > 0 ? 1.0f : -1.0f;
    for (size_t i = 0; i < floor.size(); ++i) {
        const Point a = floor[i], b = floor[(i + 1) % floor.size()];
        const float length = std::sqrt(squaredDistance(a, b));
        if (length < 0.001f || cross(a, b, position) * sign < radius * length - 0.001f)
            return false;
    }
    for (const auto& obstacle : obstacles) {
        const Point closest(clamp(position.x, obstacle.x, obstacle.x + obstacle.width),
                            clamp(position.y, obstacle.y, obstacle.y + obstacle.height));
        if (squaredDistance(position, closest) < radius * radius - 0.001f)
            return false;
    }
    return true;
}

Point KitchenLayout::move(Point position, Point direction, float speed, float dt,
                         float radius) const {
    const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    if (length < 0.001f || !std::isfinite(dt) || dt <= 0 || speed <= 0) return position;
    dt = clamp(dt, 0, 0.1f);
    direction.x /= length;
    direction.y /= length;
    const float distance = speed * dt;
    const float maxStep = radius > 2 ? radius * 0.4f : 1;
    const int steps = static_cast<int>(std::ceil(distance / maxStep));
    const float dx = direction.x * distance / steps;
    const float dy = direction.y * distance / steps;
    for (int i = 0; i < steps; ++i) {
        Point next(position.x + dx, position.y);
        if (canStand(next, radius)) position.x = next.x;
        next = Point(position.x, position.y + dy);
        if (canStand(next, radius)) position.y = next.y;
    }
    return position;
}

int KitchenLayout::findStation(Point position, Point facing, float range) const {
    int result = -1;
    float best = range * range;
    for (size_t i = 0; i < stations.size(); ++i) {
        const auto& station = stations[i];
        const float distance = squaredDistance(position, station.interaction);
        if (distance > best || facing.x * station.facing.x + facing.y * station.facing.y < 0.5f)
            continue;
        // Do not interact through a nonwalkable region to reach the service point.
        bool reachable = true;
        for (int step = 1; step <= 8; ++step) {
            const float t = step / 8.0f;
            if (!canStand(Point(position.x + (station.interaction.x - position.x) * t,
                                position.y + (station.interaction.y - position.y) * t), 1)) {
                reachable = false;
                break;
            }
        }
        if (reachable) { result = static_cast<int>(i); best = distance; }
    }
    return result;
}
}  // namespace kitchen
