#pragma once

#include "demo/attempt_repository.hpp"

namespace demo {

class MemoryAttemptRepository final : public AttemptRepository {
public:
    void SaveAttempt() override
    {
        ++count_;
    }

    int Count() const override
    {
        return count_;
    }

private:
    int count_ = 0;
};

}
