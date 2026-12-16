#pragma once
#include "gl.h"
#include "WalkRig.h"

struct WalkCamera : AfterRain::Walking::Rig
{
    void frame(Camera& camera, const AfterRain::Surface& city, Pos p, double floor, double angle, double pitch,
               double ratio, double lobby, double speed, double clock, AfterRain::Walking::Subject person = {})
    {
        const auto shot = Rig::frame(city, p, floor, angle, pitch, ratio, lobby, speed, clock, person);
        const auto ray = at(forward(shot.yaw)) * std::cos(shot.down) - Up * std::sin(shot.down);
        camera.view(at(shot.eye, shot.height), ray, ratio, shot.lens);
    }
};
