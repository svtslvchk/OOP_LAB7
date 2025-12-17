#pragma once
#include "npc.hpp"
#include "visitor.hpp"
#include <memory>

class FightVisitor : public NPCVisitor {
public:
    std::shared_ptr<NPC> attacker;
    bool fight_allowed;
    FightVisitor(std::shared_ptr<NPC> att): attacker(att), fight_allowed(false) {}
    void visit(Bear &defender) override;
    void visit(Werewolf &defender) override;    
    void visit(Bandit &defender) override;      
};