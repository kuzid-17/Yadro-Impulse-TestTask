#include "alice_bot.hpp"

#include <algorithm>
#include <queue>
#include <vector>

void AliceBot::init(const GameState& state) {
    explore_steps_limit_ = state.start_food / 2;
    explore_steps_done_ = 0;

    phase_ = Phase::Explore;

    explore_path_.clear();
    explore_step_ = 0;

    return_path_.clear();
    return_step_ = 0;
}

Resource AliceBot::bestResource(const GameState& state) const {
    const Room& room = state.rooms[state.bot_position];

    Resource best = COUNT;
    uint16_t best_total_value = 0;

    for (int i = 0; i < COUNT; i++) {
        Resource r = Resource(i);

        if (room.resources[r] == 0) {
            continue;
        }

        if (room.collected[i]) {
            continue;
        }

        uint16_t total_value = (uint16_t)room.resources[r] * state.resourceValue(r);

        if (total_value > best_total_value) {
            best_total_value = total_value;
            best = r;
        }
    }

    return best;
}

bool anyCollected(const GameState& state) {
    const Room& room = state.rooms[state.bot_position];

    for (int i = 0; i < COUNT; i++) {
        if (room.collected[i]) {
            return true;
        }
    }

    return false;
}


std::vector<uint8_t> bfsPath(const GameState& state, uint8_t from, uint8_t to) {
    int total = state.rooms.size();

    std::vector<int> parent(total, -1);
    std::vector<bool> seen(total, false);

    std::queue<uint8_t> queue;

    queue.push(from);
    seen[from] = true;

    while (!queue.empty()) {
        uint8_t cur = queue.front();
        queue.pop();

        if (cur == to) {
            break;
        }

        std::vector<uint8_t> neighbours = state.rooms[cur].neighbours;
        std::sort(neighbours.begin(), neighbours.end());

        for (uint8_t nb : neighbours) {
            if (seen[nb]) {
                continue;
            }

            if (state.rooms[nb].status != Visited) {
                continue;
            }

            seen[nb] = true;
            parent[nb] = cur;

            queue.push(nb);
        }
    }

    std::vector<uint8_t> path;

    if (!seen[to]) {
        return path;
    }

    for (int cur = to; cur != (int)from; cur = parent[cur]) {
        path.push_back((uint8_t)cur);
    }

    std::reverse(path.begin(), path.end());

    return path;
}

std::vector<uint8_t> AliceBot::pathToNearestUnvisited(const GameState& state, uint8_t from) const {
    int total = state.rooms.size();

    std::vector<int> parent(total, -1);
    std::vector<bool> seen(total, false);

    std::queue<uint8_t> queue;

    queue.push(from);
    seen[from] = true;

    uint8_t target = 255;

    while (!queue.empty() && target == 255) {
        uint8_t cur = queue.front();
        queue.pop();

        std::vector<uint8_t> neighbours = state.rooms[cur].neighbours;
        std::sort(neighbours.begin(), neighbours.end());

        for (uint8_t nb : neighbours) {
            if (seen[nb]) {
                continue;
            }

            seen[nb] = true;
            parent[nb] = cur;

            if (state.rooms[nb].status != Visited) {
                target = nb;
                break;
            }

            queue.push(nb);
        }
    }

    std::vector<uint8_t> path;

    if (target == 255) {
        return path;
    }

    for (int cur = target; cur != (int)from; cur = parent[cur]) {
        path.push_back((uint8_t)cur);
    }

    std::reverse(path.begin(), path.end());

    return path;
}

std::vector<uint8_t> AliceBot::shortestPathToStart(const GameState& state, uint8_t from) const {
    return bfsPath(state, from, 0);
}

uint8_t AliceBot::foodToReturn(const GameState& state) const {
    std::vector<uint8_t> path = shortestPathToStart(state, state.bot_position);
    return (uint8_t)path.size();
}

Action AliceBot::nextAction(const GameState& state) {
    if (phase_ == Explore) {
        if (!anyCollected(state)) {
            Resource r = bestResource(state);

            if (r != COUNT) {
                Action a;
                a.kind = Action::Collect;
                a.resource = r;

                return a;
            }
        }

        if (explore_steps_done_ >= explore_steps_limit_) {
            phase_ = Phase::Return;
            return_path_ = shortestPathToStart(state, state.bot_position);
            return_step_ = 0;
        }
    }

    if (phase_ == Phase::Explore) {
        const Room& cur_room = state.rooms[state.bot_position];
        uint8_t direct_target = 255;

        for (uint8_t nb : cur_room.neighbours) {
            if (state.rooms[nb].status != Visited) {
                if (nb < direct_target) {
                    direct_target = nb;
                }
            }
        }

        if (direct_target != 255) {
            explore_path_.clear();
            explore_step_ = 0;

            explore_steps_done_++;

            Action a;
            a.kind = Action::Go;
            a.target_room = direct_target;

            return a;
        }

        if (explore_path_.empty() || explore_step_ >= explore_path_.size()) {
            explore_path_ = pathToNearestUnvisited(state, state.bot_position);
            explore_step_ = 0;
        }

        if (explore_path_.empty()) {
            phase_ = Phase::Return;
            return_path_ = shortestPathToStart(state, state.bot_position);
            return_step_ = 0;
        } else {
            explore_steps_done_++;

            Action a;
            a.kind = Action::Go;
            a.target_room = explore_path_[explore_step_++];

            return a;
        }
    }

    if (phase_ == Phase::Return) {
        if (state.bot_position == 0) {
            Action a;
            a.kind = Action::Done;

            return a;
        }

        uint8_t steps_left = (uint8_t)(return_path_.size() - return_step_);

        if (state.food > steps_left) {
            Resource r = bestResource(state);
            if (r != COUNT) {
                Action a;
                a.kind = Action::Collect;
                a.resource = r;

                return a;
            }
        }

        Action a;
        a.kind = Action::Go;
        a.target_room = return_path_[return_step_++];

        return a;
    }

    Action a;
    a.kind = Action::Done;
    
    return a;
}
