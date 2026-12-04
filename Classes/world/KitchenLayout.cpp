// 保存地图数据、移动碰撞、工位查找
#include "KitchenLayout.h"
#include "external/json/document.h"

#include <cmath>
#include <set>

/*
fail()：填写错误信息并返回 false
point()：转换点坐标
box()：转换矩形坐标
*/
namespace kitchen {
namespace {
// 计算二维叉积（666），判断点位于边的哪一侧
float cross(Point a, Point b, Point c) {
  return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}
// 计算距离的平方，减少不必要的开平方行为
float squaredDistance(Point a, Point b) {
  const float dx = a.x - b.x, dy = a.y - b.y;
  return dx * dx + dy * dy;
}
// 限制数值在指定范围内
float clamp(float value, float low, float high) {
  return value < low ? low : (value > high ? high : value);
}
// 检查JSON数据是否是由两个数字组成的数组，和utility里的那个pair不是一个玩意儿
bool pair(const rapidjson::Value &value) {
  return value.IsArray() && value.Size() == 2 && value[0].IsNumber() &&
         value[1].IsNumber();
}
// 检查JSON数据是不是四个数字，且宽高>0
bool rectangle(const rapidjson::Value &value) {
  if (!value.IsArray() || value.Size() != 4)
    return false;
  for (rapidjson::SizeType i = 0; i < 4; ++i)
    if (!value[i].IsNumber())
      return false;
  return value[2].GetFloat() > 0 && value[3].GetFloat() > 0;
}
} // namespace

// 检查JSON是否能被成功解析
bool KitchenLayout::parse(const std::string &json, std::string &error) {
  error.clear();
  rapidjson::Document document;
  document.Parse(json.c_str()); // 输入地图配置文件的文本
  auto fail = [&error](const char *message) {
    error = message; // 发生错误时写入具体原因
    return false;
  };
  if (document.HasParseError() || !document.IsObject())
    return fail("厨房地图配置无效，检查JSON格式");
  if (!document.HasMember("image_size") ||
      !pair(document["image_size"]) || // 检查地图尺寸
      !document.HasMember("spawn") || !pair(document["spawn"]) ||     // 出生点
      !document.HasMember("floor") || !document["floor"].IsArray() || // 地板
      document["floor"].Size() < 3 ||
      !document.HasMember("obstacles") || // 障碍物
      !document["obstacles"].IsArray() ||
      !document.HasMember("stations") || // 工位列表
      !document["stations"].IsArray())
    return fail("厨房地图的参数有错误类型");

  KitchenLayout next;
  next.width = document["image_size"][0].GetFloat(); // 读取地图宽高，要求大于0
  next.height = document["image_size"][1].GetFloat();
  if (next.width <= 0 || next.height <= 0)
    return fail("地图的宽高必须为正数");
  auto point = [&next](const rapidjson::Value &p) { // 把图片坐标转化为游戏坐标
    /*图片坐标：左上角为原点，向下为正
      游戏坐标：左下角为原点，向上为正
    */
    return Point(p[0].GetFloat(),
                 next.height - p[1].GetFloat()); // 游戏y= 地图高度 - 图片 y
  };
  auto box = [&next](const rapidjson::Value &b) { // 读取矩形障碍物
    Box result;
    result.x = b[0].GetFloat();
    result.y = next.height - b[1].GetFloat() - b[3].GetFloat();
    result.width = b[2].GetFloat();
    result.height = b[3].GetFloat();
    return result;
  };
  next.spawn = point(document["spawn"]);
  for (const auto &value : document["floor"].GetArray()) {
    if (!pair(value))
      return fail("地板坐标必须同时包含x和y");
    next.floor.push_back(point(value));
  }
  float area = 0;
  for (size_t i = 0; i < next.floor.size(); ++i) {
    const Point a = next.floor[i], b = next.floor[(i + 1) % next.floor.size()];
    area += a.x * b.y - a.y * b.x;
  }
  if (std::fabs(area) < 1)
    return fail("地板围出的面积为零或太小");
  for (size_t i = 0; i < next.floor.size(); ++i) {
    const float turn =
        cross(next.floor[i], next.floor[(i + 1) % next.floor.size()],
              next.floor[(i + 2) % next.floor.size()]);
    if (turn * area < 0)
      return fail("地板轮廓必须是凸多边形");
  }
  for (const auto &value : document["obstacles"].GetArray()) {
    if (!rectangle(value))
      return fail("某个障碍物的矩形参数无效");
    next.obstacles.push_back(box(value));
  }
  std::set<std::string> ids;
  for (const auto &value :
       document["stations"].GetArray()) { // 读取每个工位的数据
    if (!value.IsObject() || !value.HasMember("id") ||
        !value["id"].IsString() || !value.HasMember("label") ||
        !value["label"].IsString() || !value.HasMember("kind") ||
        !value["kind"].IsString() || !value.HasMember("bounds") ||
        !rectangle(value["bounds"]) || !value.HasMember("interaction") ||
        !pair(value["interaction"]) || !value.HasMember("facing") ||
        !pair(value["facing"]))
      return fail("某个工位的参数无效");
    Station station;
    station.id = value["id"].GetString();
    station.label = value["label"].GetString();
    station.kind = value["kind"].GetString();
    if (value.HasMember("source_ingredient")) {
      if (!value["source_ingredient"].IsString())
        return fail("取材区食材名必须是一个字符串");
      station.sourceIngredient = value["source_ingredient"].GetString();
    }
    station.bounds = box(value["bounds"]); // 检查工位的轮廓是否有效
    if (value.HasMember("outline")) {
      const auto &polygon = value["outline"];
      if (!polygon.IsArray() || polygon.Size() < 3)
        return fail("一个工位的轮廓至少需要包含3个点");
      for (const auto &vertex : polygon.GetArray()) {
        if (!pair(vertex))
          return fail("轮廓的顶点必须包含x和y");
        const Point p = point(vertex);
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || p.x < 0 ||
            p.x > next.width || p.y < 0 || p.y > next.height)
          return fail("轮廓顶点必须在地图之内");
        station.outline.push_back(p);
      }
      float polygonArea = 0;
      for (size_t i = 0; i < station.outline.size();
           ++i) { // 检查工位编号是否为空或者重复
        const Point a = station.outline[i];
        const Point b = station.outline[(i + 1) % station.outline.size()];
        if (squaredDistance(a, b) < 0.01f)
          return fail("某个工位轮廓包含重复的工位编号");
        polygonArea += a.x * b.y - a.y * b.x;
      }
      if (std::fabs(polygonArea) < 1)
        return fail("某个工位编号为空");
      for (size_t i = 0; i < station.outline.size(); ++i) {
        const float turn =
            cross(station.outline[i],
                  station.outline[(i + 1) % station.outline.size()],
                  station.outline[(i + 2) % station.outline.size()]);
        if (turn * polygonArea < -0.001f)
          return fail("工位轮廓必须是凸多边形并且规则");
      }
    } else {
      const auto &b = station.bounds;
      station.outline = {{b.x, b.y},
                         {b.x + b.width, b.y},
                         {b.x + b.width, b.y + b.height},
                         {b.x, b.y + b.height}};
    }

    station.interaction = point(value["interaction"]);
    station.facing = // 检查工位朝向是否是零向量，并进行归一化
        Point(value["facing"][0].GetFloat(), -value["facing"][1].GetFloat());
    const float length = std::sqrt(station.facing.x * station.facing.x +
                                   station.facing.y * station.facing.y);
    if (station.id.empty() || !ids.insert(station.id).second || length < 0.001f)
      return fail("工位ID必须唯一，朝向必须为非零向量");
    station.facing.x /= length;
    station.facing.y /= length;
    if (!next.canStand(station.interaction, next.playerRadius))
      return fail("工位的交互坐标不可达");
    next.stations.push_back(station);
  } // 检查交互点和出生点能否站人
  if (!next.canStand(next.spawn, next.playerRadius))
    return fail("玩家的出生点不可达");
  // 全部成功后，将解析结果保存到当前地图对象
  *this =
      next; // 先将结果放进临时对象next，成功后再执行本语句，保证不会有只解析了一半的状态
  return true;
}
// 以 position 为脚底中心、半径为 radius 的圆能否放在地图里
bool KitchenLayout::canStand(Point position, float radius) const {
  // 地板多边形是否有效，半径是否为负数
  if (floor.size() < 3 || radius < 0)
    return false;
  float area = 0;
  for (size_t i = 0; i < floor.size(); ++i) {
    const Point a = floor[i], b = floor[(i + 1) % floor.size()];
    area += a.x * b.y - a.y * b.x;
  }
  // 玩家的园是否完整地位于地板的边界内
  const float sign = area > 0 ? 1.0f : -1.0f;
  for (size_t i = 0; i < floor.size(); ++i) {
    const Point a = floor[i], b = floor[(i + 1) % floor.size()];
    const float length = std::sqrt(squaredDistance(a, b));
    if (length < 0.001f ||
        cross(a, b, position) * sign < radius * length - 0.001f)
      return false;
  }
  // 玩家的圆是否与矩形障碍物重叠
  for (const auto &obstacle : obstacles) {
    const Point closest(
        clamp(position.x, obstacle.x, obstacle.x + obstacle.width),
        clamp(position.y, obstacle.y, obstacle.y + obstacle.height));
    if (squaredDistance(position, closest) < radius * radius - 0.001f)
      return false;
  }
  return true; // 允许站立！
}
/*
* position	当前脚底位置
  direction	输入方向
  speed	    每秒移动多少地图单位
  dt	    本次推进多少秒
  radius	碰撞半径
*/
// 计算一次移动后合法的位置
Point KitchenLayout::move(Point position, Point direction, float speed,
                          float dt, float radius) const {
  const float length =
      std::sqrt(direction.x * direction.x + direction.y * direction.y);
  if (length < 0.001f || !std::isfinite(dt) || dt <= 0 || speed <= 0)
    return position; // 没有方向、时间无效、时间不大于零或速度不大于零时，保留原位置
  dt = clamp(dt, 0, 0.1f); // 将单次 dt 限制在 0～0.1 秒
  direction.x /=
      length; // 将方向归一化，保证同时按 W+D 时，移动速度不会比单按 D 更快
  direction.y /= length;
  const float distance = speed * dt; // 计算移动距离 speed × dt
  const float maxStep = radius > 2 ? radius * 0.4f : 1;
  const int steps = static_cast<int>(
      std::ceil(distance / maxStep)); // 把较长的移动拆成多个小步
  const float dx = direction.x * distance / steps;
  const float dy = direction.y * distance / steps;
  // 每个小步先尝试横向移动，再尝试纵向移动
  for (int i = 0; i < steps; ++i) {
    Point next(position.x + dx, position.y);
    if (canStand(next, radius)) // 每次通过 canStand() 检查后才接受新位置
      position.x = next.x;
    next = Point(position.x, position.y + dy);
    if (canStand(next, radius))
      position.y = next.y;
  }
  return position; // 最终位置！！
  // ATTENTION:这个函数只返回坐标。真正把人物放到新位置，是场景代码调用setPosition()完成的
}
// 查找当前可以交互的工位，返回工位在 stations 中的下标，找不到返回-1
int KitchenLayout::findStation(Point position, Point facing,
                               float range) const {
  int result = -1;
  float best = range * range;
  for (size_t i = 0; i < stations.size(); ++i) {
    const auto &station = stations[i];
    const float distance = squaredDistance(position, station.interaction);
    if (distance > best || // 玩家距离工位交互点不超过 range
        facing.x * station.facing.x + facing.y * station.facing.y < 0.5f)
      // 朝向通过点积判断，玩家朝向与工位要求的朝向基本一致
      // 允许大约 60 度以内的方向偏差
      continue;

    bool reachable = true;
    for (int step = 1; step <= 8; ++step) {
      const float t = step / 8.0f;
      if (!canStand( // 玩家到交互点之间的路径采样点可以通行
              Point(position.x + (station.interaction.x - position.x) * t,
                    position.y + (station.interaction.y - position.y) * t),
              1)) {
        reachable = false;
        break;
      }
    }
    if (reachable) {
      result = static_cast<int>(i);
      best = distance; // 多个工位都符合条件时，选较近的一个
    }
  }
  return result;
}
} // namespace kitchen
