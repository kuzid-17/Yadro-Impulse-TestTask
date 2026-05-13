#pragma once

#include "types.hpp"

#include <string>

class Dungeon {
public:
    bool load(const std::string& filename);

    const std::string& errorLine() const {
        return error_line_;
    }

    GameState buildState() const;

private:
    struct RoomData {
        std::vector<uint8_t> neighbours;
        Resources resources;
    };

    std::vector<RoomData> rooms_;
    uint8_t N_;
    uint8_t M_;
    Resource target_;
    std::string error_line_;

    bool parseRoomLine(const std::string& line, bool is_start_room);
    bool parseNeighbours(const std::string& token, std::vector<uint8_t>& out);
    bool parseFoodLine(const std::string& line);
};
