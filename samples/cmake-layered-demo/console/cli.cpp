#include "demo/cli.hpp"
#include "demo/submission_service.hpp"

#include <iostream>

namespace demo {

int RunCli(SubmissionService& service, std::string_view solution)
{
    const bool accepted = service.Submit(solution);
    std::cout << "Attempts: " << service.AttemptCount() << '\n';
    return accepted ? 0 : 1;
}

}
