#pragma once
#include "npc.hpp"
#include "visitor.hpp"
#include <string>
#include <iostream>

class Bear : public NPC {
public:
    Bear(int x, int y): NPC(BearType, x, y, 5, 10) {}  
    
    void accept(NPCVisitor &visitor) override {
        visitor.visit(*this);
    }
    
    void print() override {
        std::cout << "Bear";
    }
    
    std::string get_name() const {
        return "Bear";
    }
    
    char get_symbol() const {
        return 'B';
    }
};

class Werewolf : public NPC {
public:
    Werewolf(int x, int y): NPC(WerewolfType, x, y, 40, 5) {} 
    
    void accept(NPCVisitor &visitor) override {
        visitor.visit(*this);
    }
    
    void print() override {
        std::cout << "Werewolf";
    }
    
    std::string get_name() const {
        return "Werewolf";
    }
    
    char get_symbol() const {
        return 'W';
    }
};

class Bandit : public NPC {
public:
    Bandit(int x, int y): NPC(BanditType, x, y, 10, 10) {}  
    
    void accept(NPCVisitor &visitor) override {
        visitor.visit(*this);
    }
    
    void print() override {
        std::cout << "Bandit";
    }
    
    std::string get_name() const {
        return "Bandit";
    }
    
    char get_symbol() const {
        return 'R';
    }
};