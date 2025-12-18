#pragma once
#include "observer.hpp"
#include "visitor.hpp"
#include <memory>
#include <mutex>
#include <atomic>
#include <cstdlib>

enum NpcType {
    Unknown = 0,
    BearType = 1,
    WerewolfType = 2,  
    BanditType = 3,    
};

class NPCVisitor;

class NPC {
public:
    NpcType type;
    int x, y;
    int move_distance;      
    int kill_distance;
    std::atomic<bool> alive;

    mutable std::mutex mtx;

    NPC(NpcType t, int _x, int _y, int md, int kd): type(t), x(_x), y(_y), move_distance(md), kill_distance(kd),alive(true) {}

    virtual ~NPC() = default;

    void move(int max_x, int max_y) {
        std::lock_guard<std::mutex> lck(mtx);
        int dx = (std::rand() % (2 * move_distance + 1)) - move_distance;
        int dy = (std::rand() % (2 * move_distance + 1)) - move_distance;
        x = std::max(0, std::min(max_x, x + dx));
        y = std::max(0, std::min(max_y, y + dy));
    }

    bool is_alive() const { return alive.load(); }

    bool is_close(const std::shared_ptr<NPC> &other) {
        std::lock_guard<std::mutex> lck1(mtx);
        std::lock_guard<std::mutex> lck2(other->mtx);
        int dx = x - other->x;
        int dy = y - other->y;

        return (dx * dx + dy * dy) <= (kill_distance * kill_distance);
    }

    virtual void accept(NPCVisitor &visitor) = 0;
    virtual void print() = 0;
    virtual std::string get_name() const = 0;
    virtual char get_symbol() const = 0;
};