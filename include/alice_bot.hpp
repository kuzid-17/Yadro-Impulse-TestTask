#pragma once

#include "simulator.hpp"

class AliceBot : public Bot {
public:
    void init(const GameState& state) override;
    Action nextAction(const GameState& state) override;

private:
    enum Phase {
        Explore,
        Return
    };

    Phase phase_ = Phase::Explore;

    uint8_t explore_steps_limit_;
    uint8_t explore_steps_done_;

    std::vector<uint8_t> explore_path_;
    size_t explore_step_;

    std::vector<uint8_t> return_path_;
    size_t return_step_;

    Resource bestResource(const GameState& state) const;
    std::vector<uint8_t> pathToNearestUnvisited(const GameState& state, uint8_t from) const;
    std::vector<uint8_t> shortestPathToStart(const GameState& state, uint8_t from) const;
    uint8_t foodToReturn(const GameState& state) const;
};
