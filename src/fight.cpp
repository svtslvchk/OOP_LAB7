#include "../includes/fight.hpp"
#include "../includes/entities.hpp"

void FightVisitor::visit(Bear &defender) {
    if (attacker->type == WerewolfType) {
        fight_allowed = true;
    } else {
        fight_allowed = false;
    }
}

void FightVisitor::visit(Werewolf &defender) {
    if (attacker->type == BanditType) {
        fight_allowed = true;
    } else {
        fight_allowed = false;
    }
}

void FightVisitor::visit(Bandit &defender) {
    if (attacker->type == BearType) {
        fight_allowed = true;
    } else {
        fight_allowed = false;
    }
}