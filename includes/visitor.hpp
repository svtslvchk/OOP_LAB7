#pragma once

class Bear;
class Werewolf;  
class Bandit;    

class NPCVisitor {
public:
    virtual void visit(Bear &bear) = 0;
    virtual void visit(Werewolf &werewolf) = 0;  
    virtual void visit(Bandit &bandit) = 0;      
    virtual ~NPCVisitor() = default;
};