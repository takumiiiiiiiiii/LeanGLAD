#pragma once
#include <iostream>
#include <functional>
#include <deque>
class Sequencer {
public:
    void After(float delaySeconds, std::function<void()> action);

    void Update(float deltaTime);

    bool IsFinished() const;

private:
    struct Step { float delay; std::function<void()> action; };
    //dequeは両端からpush/popできるキュー
    std::deque<Step> steps;
    float elapsed = 0.0f;
};