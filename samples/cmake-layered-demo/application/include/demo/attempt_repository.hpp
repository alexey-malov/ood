#pragma once

namespace demo {

class AttemptRepository {
public:
    virtual ~AttemptRepository() = default;

    virtual void SaveAttempt() = 0;
    virtual int Count() const = 0;
};

}
