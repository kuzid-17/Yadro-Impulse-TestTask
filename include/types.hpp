#pragma once

#include <vector>
#include <cstdint>

enum Resource {
    IRON,
    GOLD,
    GEMS,
    EXP,
    COUNT
};

const uint8_t RESOURCE_VALUE[COUNT] = {7, 11, 23, 1};

struct Resources {
    uint16_t amount[COUNT] = {};

    uint16_t& operator[](Resource resource) {
        return amount[(int)resource];
    }

    uint16_t operator[](Resource resource) const {
        return amount[(int)resource];
    }
};

enum RoomStatus {
    Visited,
    Visible,
    Unknown,
};

struct Room {
    RoomStatus status = Unknown;
    std::vector<uint8_t> neighbours;
    Resources resources;
    bool collected[COUNT] = {};
};

struct GameState {
    std::vector<Room> rooms;
    uint8_t room_count;
    uint8_t bot_position;
    uint8_t start_food;
    uint8_t food;
    Resource target_resource;
    Resources collected;

    uint8_t resourceValue(Resource resource) const {
        uint8_t value = RESOURCE_VALUE[resource];
        if (resource == target_resource) {
            value <<= 1;
        }
        return value;
    }

    uint32_t totalValue() const {
        uint32_t sum = 0;
        for (int i = 0; i < COUNT; i++) {
            sum += collected.amount[i] * resourceValue(Resource(i));
        }
        return sum;
    }
};
