#include "simulator.hpp"

#include <fstream>
#include <string>

const char* resourceName(Resource r) {
    if (r == IRON) {
        return "iron";
    }

    if (r == GOLD) {
        return "gold";
    }

    if (r == GEMS) {
        return "gems";
    }

    return "exp";
}

Simulator::Simulator(const std::string& outputFile) {
    output_file_ = outputFile;
    buffer_.clear();
}

void Simulator::removeLastLine() {
    if (buffer_.empty()) {
        return;
    }

    if (buffer_.back() == '\n') {
        buffer_.pop_back();
    }

    size_t pos = buffer_.rfind('\n');
    if (pos == std::string::npos) {
        buffer_.clear();
    } else {
        buffer_.resize(pos + 1);
    }
}

void Simulator::updateVisibility(GameState& state, uint8_t roomId) {
    for (uint8_t neighbourId : state.rooms[roomId].neighbours) {
        Room& neighbour = state.rooms[neighbourId];
        if (neighbour.status == Unknown) {
            neighbour.status = Visible;
        }
    }
}

bool Simulator::applyGo(GameState& state, const Action& action) {
    state.bot_position = action.target_room;
    state.food--;

    Room& room = state.rooms[action.target_room];
    room.status = Visited;

    updateVisibility(state, action.target_room);
    writeGo(action.target_room);
    writeState(state);

    return true;
}

bool Simulator::applyCollect(GameState& state, const Action& action) {
    Room& room = state.rooms[state.bot_position];
    Resource r = action.resource;

    bool any_collected = false;
    for (int i = 0; i < COUNT; i++) {
        if (room.collected[i]) {
            any_collected = true;
            break;
        }
    }

    if (any_collected) {
        state.food--;
    }

    state.collected[r] += room.resources[r];
    room.resources[r] = 0;
    room.collected[r] = true;

    writeCollect(r);
    writeState(state);

    return true;
}

void Simulator::writeGo(uint8_t roomId) {
    buffer_ += "go ";
    buffer_ += std::to_string(roomId);
    buffer_ += "\n";
}

void Simulator::writeCollect(Resource r) {
    buffer_ += "collect ";
    buffer_ += resourceName(r);
    buffer_ += "\n";
}

void Simulator::writeState(const GameState& state) {
    const Room& room = state.rooms[state.bot_position];

    buffer_ += "state ";
    buffer_ += std::to_string(state.bot_position);

    for (int i = 0; i < COUNT; i++) {
        if (room.collected[i]) {
            buffer_ += " _";
        } else {
            buffer_ += " ";
            buffer_ += std::to_string(room.resources.amount[i]);
        }
    }

    buffer_ += "\n";
}

void Simulator::writeResult(const GameState& state) {
    buffer_ += "result";

    for (int i = 0; i < COUNT; i++) {
        buffer_ += " ";
        buffer_ += std::to_string(state.collected.amount[i]);
    }

    buffer_ += " ";
    buffer_ += std::to_string(state.totalValue());
    buffer_ += "\n";
}

bool Simulator::run(GameState& state, Bot& bot) {
    updateVisibility(state, 0);
    bot.init(state);

    while (true) {
        Action action = bot.nextAction(state);
        if (action.kind == Action::Done) {
            removeLastLine();
            writeResult(state);
            break;
        }

        if (action.kind == Action::Go) {
            applyGo(state, action);
        } else if (action.kind == Action::Collect) {
            applyCollect(state, action);
        }
    }

    std::ofstream out(output_file_);
    out << buffer_;

    return true;
}
