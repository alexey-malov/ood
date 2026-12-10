#include "demo/submission_service.hpp"
#include "demo/attempt_repository.hpp"
#include "demo/submission.hpp"

namespace demo {

SubmissionService::SubmissionService(AttemptRepository& attempts)
    : attempts_(attempts)
{
}

bool SubmissionService::Submit(std::string_view solution)
{
    if (!CanSubmit(solution)) {
        return false;
    }

    attempts_.SaveAttempt();
    return true;
}

int SubmissionService::AttemptCount() const
{
    return attempts_.Count();
}

}
