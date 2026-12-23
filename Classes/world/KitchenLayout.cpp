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
    // 未配置时为零，只有普通台面能设置初始盘堆。
    if (value.HasMember("initial_plates")) {
        const auto& count = value["initial_plates"];
        if (!count.IsInt() || count.GetInt() < 0)
            return fail("初始盘数必须是非负整数");
        if (count.GetInt() > 0 && station.kind != "emptyArea")
            return fail("初始盘堆只能放在普通台面上");
        station.initialPlateCount = count.GetInt();
    }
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

    if (value.HasMember("item_display")) {
      const auto &display = value["item_display"];
      if (!display.IsArray() || display.Size() != 3 || !display[0].IsNumber() ||
          !display[1].IsNumber() || !display[2].IsNumber())
        return fail("工位物品显示参数应包含横坐标、纵坐标和半径");
      const float x = display[0].GetFloat();
      const float y = display[1].GetFloat();
      const float radius = display[2].GetFloat();
      if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(radius) ||
          x < 0 || x > next.width || y < 0 || y > next.height || radius <= 0)
        return fail("工位物品显示的位置或半径无效");
      station.itemDisplay = Point(x, next.height - y);
      station.itemRadius = radius;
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

    if (value.HasMember("extra_approaches")) { // 检查当前工位有没有额外站位字段
      const auto &approaches = value["extra_approaches"];
      if (!approaches.IsArray())
        return fail("额外交互站位必须是一个数组");
      // 逐条读取数组
      for (const auto &entry : approaches.GetArray()) { // entry代表一条站位
        if (!entry.IsObject() || !entry.HasMember("interaction") ||
            !pair(entry["interaction"]) || !entry.HasMember("facing") ||
            !pair(entry["facing"]))
          return fail("额外交互站位需要有效的坐标和朝向");
        // 将图片坐标转化为游戏坐标
        StationApproach approach; // 创建待保存的站位
        approach.interaction = point(entry["interaction"]);
        approach.facing = Point(entry["facing"][0].GetFloat(),
                                -entry["facing"][1].GetFloat());
        // 检查是否站的下，再将朝向变为单位向量
        const float length = std::hypot(approach.facing.x, approach.facing.y);
        if (!std::isfinite(length) || length < 0.001f ||
            !std::isfinite(approach.interaction.x) ||
            !std::isfinite(approach.interaction.y) ||
            !next.canStand(approach.interaction, next.playerRadius))
          return fail("额外交互站位不可达或朝向无效");

        approach.facing.x /= length;
        approach.facing.y /= length;
        station.extraApproaches.push_back(approach);
      }
    }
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

/*
move 函数
│
├─ 输入检查
├─ 原有速度、方向、dx、dy 计算
├─ 新增地板排列方向计算
│
├─ 移动小步循环 for (step ...)
│  │
│  ├─ 尝试完整移动
│  ├─ 定义 best、bestProgress 和 consider
│  │
│  ├─ 遍历地板边 for (i ...)
│  │  ├─ 计算边界方向和距离
│  │  ├─ 计算沿边位移
│  │  ├─ 向内微调
│  │  └─ consider(candidate)
│  │
│  ├─ 尝试横向候选
│  ├─ 尝试纵向候选
│  └─ position = best
│
└─ return position
*/
// 计算一次移动后合法的位置
Point KitchenLayout::move(Point position, Point direction, float speed,
                          float dt, float radius,
                          const Point *otherPlayer) const {
  const float length =
      std::sqrt(direction.x * direction.x + direction.y * direction.y);
  if (!std::isfinite(length) || length < 0.001f || !std::isfinite(dt) ||
      dt <= 0 || !std::isfinite(speed) || speed <= 0 ||
      !std::isfinite(radius) || radius < 0 || !std::isfinite(position.x) ||
      !std::isfinite(position.y) ||
      !canStand(position,
                radius)) // 数值必须有效、半径>0、当前脚底位置必须允许站立
    return position; // 没有移动请求、输入异常、没有方向、时间无效、时间不大于零或速度不大于零时，保留原位置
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
  // 两名玩家脚底中心之间允许的最小距离。
  const float separation = 2.0f * playerBodyRadius;

  // 判断玩家能否移动到候选位置。
  const auto canStep =
      [&](Point candidate) { // candidate为两个玩家准备移动到的位置
        return canStand(candidate, radius) &&
               (!otherPlayer || squaredDistance(candidate, *otherPlayer) >=
                                    separation * separation);
      };
  // 地板内侧方向计算
  float area = 0; // floor 保存地板边界的顶点
  for (size_t i = 0; i < floor.size();
       ++i) { //// 根据顶点排列顺序，确定地板边界的内侧方向
    const Point a = floor[i];
    const Point b = floor[(i + 1) % floor.size()];
    area += a.x * b.y - a.y * b.x;
  }
  const float sign = area > 0 ? 1.0f : -1.0f; // sign 用来确定哪一侧是地板内部
  // 每个小步先尝试横向移动，再尝试纵向移动
  for (int step = 0; step < steps; ++step) {
    const Point wanted(position.x + dx,
                       position.y + dy); // 先计算这一步原本想走的位置

    // 完整位移能够通过碰撞检查时，直接移动
    if (canStep(wanted)) {
      position = wanted;
      continue;
    }

    Point best = position;
    float bestProgress = 0;
    // 记录最佳候选位置
    auto consider = [&](Point candidate) {
      // 检查候选位置沿输入方向的前进量。
      const float progress =
          (candidate.x - position.x) * dx + (candidate.y - position.y) * dy;

      // 只记录前进量更大、并且没有发生碰撞的位置
      if (progress > bestProgress + 0.000001f && canStep(candidate)) {
        best = candidate;
        bestProgress = progress;
      }
    };
    // 斜着撞到队友时，允许沿着碰撞圆的边缘移动
    if (otherPlayer &&
        squaredDistance(wanted, *otherPlayer) < separation * separation) {

      // 计算从队友指向当前玩家的向量
      const float rx = position.x - otherPlayer->x;
      const float ry = position.y - otherPlayer->y;

      // 两名玩家当前的实际距离
      const float gap = std::hypot(rx, ry);

      if (gap > 0.001f) {

        // 计算碰撞圆的单位切线方向。
        const float tx = -ry / gap;
        const float ty = rx / gap;

        // 保留沿切线方向的移动量。
        const float along = dx * tx + dy * ty;

        // 将绕行位置交给原有候选位置判断。
        consider(Point(position.x + tx * along, position.y + ty * along));
      }
    }
    // 遍历每一条地板边，寻找挡住本次移动的边界。
    for (size_t i = 0; i < floor.size(); ++i) {
      // 一条边的两个端点
      const Point a = floor[i];
      const Point b = floor[(i + 1) % floor.size()];
      // 这条边的方向
      const float ex = b.x - a.x;
      const float ey = b.y - a.y;
      // 边的长度
      const float edgeLength = std::sqrt(ex * ex + ey * ey);

      if (edgeLength < 0.001f)
        continue;
      // 目标脚底中心到这条边的有符号距离
      const float targetDistance = sign * cross(a, b, wanted) / edgeLength;

      if (targetDistance >= radius)
        continue; // 目标位置距离这条边足够远，说明这条边没有阻挡本次移动，就跳过它

      // 得到边界的单位方向。
      const float tx = ex / edgeLength;
      const float ty = ey / edgeLength;
      // 然按 W 时 dx = 0，但斜边的方向 tx 不为零
      // 所以计算出来的 candidate.x 可以发生变化

      // 保留本次位移中沿边界方向的部分。
      const float along = dx * tx + dy * ty;

      Point candidate(position.x + tx * along, position.y + ty * along);

      // 向地板内侧保留极小间隙，减少浮点误差导致的卡住。
      const float nx = -ty * sign;
      const float ny = tx * sign;

      const float currentDistance = sign * cross(a, b, candidate) / edgeLength;

      const float correction = radius + 0.02f - currentDistance;

      if (correction > 0) {
        candidate.x += nx * correction;
        candidate.y += ny * correction;
      }

      // 将沿边滑动的位置交给候选检查。
      consider(candidate);
    }
    // 继续尝试横向或纵向移动，兼容矩形障碍物
    consider(Point(position.x + dx, position.y));
    consider(Point(position.x, position.y + dy));

    // 将这一小步最终选中的合法位置保存下来
    position = best;
    /*
    三种候选会参与比较：
    1. 沿地板边界滑动的位置。
    2. 只水平移动的位置。
    3. 只竖直移动的位置
    如果全部不合法，best仍然等于原位置，人物就停下
    */
  }
  return position; // 最终位置！！
  // ATTENTION:这个函数只返回坐标。真正把人物放到新位置，是场景代码调用setPosition()完成的
}
// 查找当前可以交互的工位，返回工位在 stations 中的下标，找不到返回-1
int KitchenLayout::findStation(Point position, Point facing, float range,
                               Point *selectedInteraction) const {
  int result = -1;
  float best = range * range;
  for (size_t i = 0; i < stations.size(); ++i) { // i为工位的下标
    const auto &station = stations[i];
    // side为当前工位的站位下标
    for (size_t side = 0; side <= station.extraApproaches.size(); ++side) {
      const StationApproach approach =
          side == 0 ? StationApproach{station.interaction, station.facing}
                    : station.extraApproaches[side - 1];
      const float distance = squaredDistance(position, approach.interaction);
      if (distance > best || // 1、玩家距离工位交互点不超过 range
          facing.x * approach.facing.x + facing.y * approach.facing.y < 0.5f)
        // 2、朝向通过点积判断，玩家朝向与工位要求的朝向基本一致
        // 3、允许大约 60 度以内的方向偏差
        continue;

      bool reachable = true;
      for (int step = 1; step <= 8; ++step) {
        const float t = step / 8.0f;
        if (!canStand( // 玩家到交互点之间的路径采样点可以通行
                Point(position.x + (approach.interaction.x - position.x) * t,
                      position.y + (approach.interaction.y - position.y) * t),
                1)) {
          reachable = false;
          break;
        }
      }
      if (reachable) {
        result = static_cast<int>(i);
        best = distance; // 多个工位都符合条件时，选较近的一个
        if (selectedInteraction)
          *selectedInteraction =
              approach.interaction; // 将当前最佳站位写回调用者提供的变量
      }
    }
  }
  return result;
}
} // namespace kitchen
