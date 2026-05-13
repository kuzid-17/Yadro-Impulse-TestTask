#include "dungeon.hpp"

#include <fstream>
#include <sstream>
#include <string>

bool parseResource(const std::string& s, Resource& out) {
    if (s == "iron") {
        out = IRON;
        return true;
    }

    if (s == "gold") {
        out = GOLD;
        return true;
    }

    if (s == "gems") {
        out = GEMS;
        return true;
    }

    if (s == "exp") {
        out = EXP;
        return true;
    }

    return false;
}

bool parseUint8(const std::string& s, uint8_t& out, uint8_t min_val = 0, uint8_t max_val = 255) {
    if (s.empty()) {
        return false;
    }

    for (char c : s) {
        if (c < '0' || c > '9') {
            return false;
        }
    }

    int v = std::stoi(s);
    if (v < min_val || v > max_val) {
        return false;
    }

    out = (uint8_t)v;

    return true;
}

bool Dungeon::parseNeighbours(const std::string& token, std::vector<uint8_t>& out) {
    std::stringstream ss(token);
    std::string part;

    while (std::getline(ss, part, ',')) {
        if (part.empty()) {
            return false;
        }

        uint8_t id;
        if (!parseUint8(part, id, 0, N_)) {
            return false;
        }

        if (id == (uint8_t)rooms_.size()) {
            return false;
        }

        for (uint8_t existing : out) {
            if (existing == id) {
                return false;
            }
        }

        out.push_back(id);
    }

    return !out.empty();
}

bool Dungeon::parseRoomLine(const std::string& line, bool is_start_room) {
    std::istringstream ss(line);
    std::string token;

    if (!(ss >> token)) {
        return false;
    }

    uint8_t id;
    if (!parseUint8(token, id, 0, N_)) {
        return false;
    }

    if (id != (uint8_t)rooms_.size()) {
        return false;
    }

    if (!(ss >> token)) {
        return false;
    }

    std::vector<uint8_t> neighbours;
    if (!parseNeighbours(token, neighbours)) {
        return false;
    }

    Resources res;

    if (is_start_room) {
        std::vector<std::string> rest_tokens;
        while (ss >> token) {
            rest_tokens.push_back(token);
        }

        if (rest_tokens.empty()) {
        } else if (rest_tokens.size() == COUNT) {

            for (int i = 0; i < COUNT; i++) {
                uint8_t amount;
                if (!parseUint8(rest_tokens[i], amount)) {
                    return false;
                }

                if (amount != 0) {
                    return false;
                }

                res.amount[i] = amount;
            }
        } else {
            return false;
        }
    } else {
        Resource order[COUNT] = {IRON, GOLD, GEMS, EXP};
        for (int i = 0; i < COUNT; i++) {
            if (!(ss >> token)) {
                return false;
            }

            uint8_t amount;
            if (!parseUint8(token, amount)) {
                return false;
            }

            res[order[i]] = amount;
        }

        if (ss >> token) {
            return false;
        }
    }

    RoomData rd;
    rd.neighbours = std::move(neighbours);
    rd.resources = res;

    rooms_.push_back(std::move(rd));

    return true;
}

bool Dungeon::parseFoodLine(const std::string& line) {
    std::istringstream ss(line);
    std::string token;

    if (!(ss >> token)) {
        return false;
    }

    if (!parseUint8(token, M_, 2, 255)) {
        return false;
    }

    if (!(ss >> token)) {
        return false;
    }

    if (!parseResource(token, target_)) {
        return false;
    }

    if (ss >> token) {
        return false;
    }

    return true;
}

bool Dungeon::load(const std::string& filename) {
    std::ifstream file(filename);

    if (!file.is_open()) {
        error_line_ = "cannot open file";
        return false;
    }

    std::string line;
    if (!std::getline(file, line)) {
        error_line_ = line;
        return false;
    }

    uint8_t n;
    if (!parseUint8(line, n, 1, 255)) {
        error_line_ = line;
        return false;
    }

    N_ = n;
    rooms_.reserve(N_ + 1);

    for (int id = 0; id <= N_; id++) {
        if (!std::getline(file, line)) {
            error_line_ = line;
            return false;
        }

        bool is_start = (id == 0);
        if (!parseRoomLine(line, is_start)) {
            error_line_ = line;
            return false;
        }
    }

    if (!std::getline(file, line)) {
        error_line_ = line;
        return false;
    }

    if (!parseFoodLine(line)) {
        error_line_ = line;
        return false;
    }

    if (std::getline(file, line)) {
        error_line_ = line;
        return false;
    }

    for (int i = 0; i <= N_; i++) {
        for (uint8_t nb : rooms_[i].neighbours) {
            bool back_found = false;

            for (uint8_t back : rooms_[nb].neighbours) {
                if (back == (uint8_t)i) {
                    back_found = true;
                    break;
                }
            }

            if (!back_found) {
                error_line_ = std::to_string(i) + " ";

                for (size_t k = 0; k < rooms_[i].neighbours.size(); k++) {
                    if (k) {
                        error_line_ += ",";
                    }
                    error_line_ += std::to_string(rooms_[i].neighbours[k]);
                }

                return false;
            }
        }
    }
    
    return true;
}

GameState Dungeon::buildState() const {
    GameState state;

    state.room_count = N_;
    state.start_food = M_;
    state.food = M_;
    state.target_resource = target_;
    state.bot_position = 0;

    state.rooms.resize(N_ + 1);

    for (int i = 0; i <= N_; i++) {
        Room& room = state.rooms[i];
        room.neighbours = rooms_[i].neighbours;
        room.resources = rooms_[i].resources;

        if (i == 0) {
            room.status = Visited;
        } else {
            room.status = Unknown;
        }
    }

    return state;
}
