#pragma once

#include "types.hpp"

#include <string>
#include <fstream>

struct Action {
    enum Kind {
        Go,
        Collect,
        Done
    };
    
    Kind kind;
    uint8_t target_room;
    Resource resource;

    bool is_final_return = false;
};

class Bot {
public:
    virtual ~Bot() = default;
    virtual void init(const GameState& state) = 0;
    virtual Action nextAction(const GameState& state) = 0;
};

class Simulator {
public:
    Simulator(const std::string& outputFile);

    bool run(GameState& state, Bot& bot);

private:
    std::string output_file_;
    std::string buffer_;

    bool applyGo(GameState& state, const Action& action);
    bool applyCollect(GameState& state, const Action& action);

    void writeGo(uint8_t roomId);
    void writeCollect(Resource r);
    void writeState(const GameState& state);
    void writeResult(const GameState& state);
    void updateVisibility(GameState& state, uint8_t roomId);

    void removeLastLine();
};
