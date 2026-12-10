#pragma once

#include <string_view>

namespace demo {

class AttemptRepository;

class SubmissionService {
public:
    explicit SubmissionService(AttemptRepository& attempts);

    bool Submit(std::string_view solution);
    int AttemptCount() const;

private:
    AttemptRepository& attempts_;
};

}
