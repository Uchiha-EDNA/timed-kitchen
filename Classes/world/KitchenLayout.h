#ifndef KITCHEN_LAYOUT_H
#define KITCHEN_LAYOUT_H

#include <string>
#include <vector>

namespace kitchen {

// 一个二维点或者！二维方向！
struct Point {
  float x = 0;       // 横坐标或方向的横向分量
  float y = 0;       // 纵坐标或方向的纵向分量
  Point() = default; // 默认得到（0，0）
  Point(float px, float py) : x(px), y(py) {}
};
// 一个轴对称矩形
struct Box {
  float x = 0;
  float y = 0;      //(x,y)是矩形左下角的坐标
  float width = 0;  // 宽
  float height = 0; // 高
};

// 接触到工位的方式
struct StationApproach {
  Point interaction; // 玩家可以站的位置
  Point facing;      // 玩家站在这个位置时应面向的方向
};

// 地图上的一个工位
struct Station {
  std::string id;    // 唯一变量名，riceArea,emptyArea,etc.，区分哪一个工位
  std::string label; // 给玩家看的
  std::string
      kind; // 工位类型的字符串，区分是哪一类工位，比如plate_01和02都是plate
  std::string sourceIngredient; // 取材区提供的食材
  int initialPlateCount = 0; // 普通台面开局摆放的干净空盘数量。
  Box bounds;                   // 基础矩形的范围
  std::vector<Point>
      outline; // 与台面透视形状对应的多边形轮廓（收集点连成线），用来画选框的
  std::vector<StationApproach> extraApproaches; // 额外可以接触到工位的位置
  Point itemDisplay;    // 可选的物品绘制位置，使用地图坐标。
  float itemRadius = 0; // 大于零时使用绘制位置与半径。
  Point interaction; // 玩家靠近后可以操作这个工位的点，主要是计算玩家是否靠近
  Point facing;      // 操作这个工位要求的朝向
};

class KitchenLayout {
public:
  bool parse(const std::string &json, std::string &error);
  bool canStand(Point position, float radius) const;
  Point move(Point position, Point direction, float speed, float dt,
             float radius, const Point *otherPlayer = nullptr)
      const; // otherPlayer为另一位玩家的位置，默认为单人模式
  int findStation(Point position, Point facing, float range,
                  Point *selectedInteraction = nullptr) const;

  float width = 0; // 地图原始的尺寸
  float height = 0;
  // 以下数值单位均为数值像素点
  float playerRadius = 18;       // 玩家脚底产生碰撞的圆半径
  float playerBodyRadius = 10;   // 两名厨师之间的碰撞半径
  float playerSpeed = 320;       // 移动速度，/个地图单位
  Point spawn;                   // 玩家出生点
  std::vector<Point> floor;      // 可行走区域的多边形顶点
  std::vector<Box> obstacles;    // 额外的矩形碰撞物
  std::vector<Station> stations; // 所有的工位大集合！
};

} // namespace kitchen
#endif
