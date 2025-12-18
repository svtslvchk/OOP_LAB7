#pragma once

class NPC;

class IFightObserver {
public:
    virtual ~IFightObserver() = default;
};

class TextObserver : public IFightObserver {};
class FileObserver : public IFightObserver {};