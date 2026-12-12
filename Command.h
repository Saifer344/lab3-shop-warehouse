#pragma once
#include <string>
#include <memory>

using namespace std;

class Command {
public:
    virtual ~Command() = default;
    virtual void execute() = 0;
    virtual string getDescription() const = 0;
};
