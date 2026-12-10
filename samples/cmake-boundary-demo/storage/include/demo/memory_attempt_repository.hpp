#pragma once

namespace demo {

class MemoryAttemptRepository {
public:
    MemoryAttemptRepository()
        : count_(0)
    {
    }

    void SaveAttempt()
    {
        ++count_;
    }

    int Count() const
    {
        return count_;
    }

private:
    int count_;
};

}
