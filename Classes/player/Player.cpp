#include "Player.h"

USING_NS_CC;

bool Player::init() {
    if (!Node::init()) return false;
    // A temporary chef made from shapes. Position refers to the feet, not the hat.
    auto shadow = DrawNode::create();
    shadow->drawSolidCircle(Vec2::ZERO, 18, 0, 24, 1.0f, 0.4f, Color4F(0, 0, 0, 0.25f));
    addChild(shadow);
    auto body = DrawNode::create();
    body->drawSolidRect(Vec2(-12, 1), Vec2(-2, 12), Color4F(0.16f, 0.20f, 0.25f, 1));
    body->drawSolidRect(Vec2(2, 1), Vec2(12, 12), Color4F(0.16f, 0.20f, 0.25f, 1));
    body->drawSolidCircle(Vec2(0, 23), 17, 0, 24, Color4F(0.12f, 0.65f, 0.70f, 1));
    body->drawSolidRect(Vec2(-9, 10), Vec2(9, 31), Color4F(0.95f, 0.95f, 0.89f, 1));
    body->drawSolidCircle(Vec2(0, 39), 13, 0, 24, Color4F(1, 0.79f, 0.59f, 1));
    body->drawSolidCircle(Vec2(-4, 41), 1.5f, 0, 10, Color4F::BLACK);
    body->drawSolidCircle(Vec2(4, 41), 1.5f, 0, 10, Color4F::BLACK);
    body->drawSolidRect(Vec2(-15, 46), Vec2(15, 54), Color4F::WHITE);
    body->drawSolidCircle(Vec2(-11, 58), 9, 0, 16, Color4F::WHITE);
    body->drawSolidCircle(Vec2(0, 62), 10, 0, 16, Color4F::WHITE);
    body->drawSolidCircle(Vec2(11, 58), 9, 0, 16, Color4F::WHITE);
    addChild(body, 1);
    _arrow = DrawNode::create();
    addChild(_arrow, 2);
    setFacing(_facing);
    return true;
}

void Player::setFacing(Vec2 direction) {
    if (direction.lengthSquared() < 0.001f) return;
    _facing = direction.getNormalized();
    _arrow->clear();
    const Vec2 side(-_facing.y, _facing.x);
    const Vec2 tip = _facing * 38;
    const Vec2 vertices[] = {tip, _facing * 25 + side * 7, _facing * 25 - side * 7};
    _arrow->drawSolidPoly(vertices, 3, Color4F(1, 0.82f, 0.12f, 1));
}
