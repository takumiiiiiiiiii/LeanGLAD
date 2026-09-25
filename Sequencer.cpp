#include "Sequencer.h"


void Sequencer::After(float delaySeconds, std::function<void()> action) {
        steps.push_back({delaySeconds, action});
}

void Sequencer::Update(float deltaTime) {
        if (steps.empty()) return;
        elapsed += deltaTime;
        if (elapsed >= steps.front().delay) {
            elapsed = 0.0f;
            auto action = steps.front().action;
            steps.pop_front();
            action(); // ここで次のAfter()呼び出しも可能(可変シーケンスに)
        }
}

bool Sequencer::IsFinished() const { return steps.empty(); }
