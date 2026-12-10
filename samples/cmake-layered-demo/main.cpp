#include "demo/cli.hpp"
#include "demo/memory_attempt_repository.hpp"
#include "demo/submission_service.hpp"

#include <iostream>

int main(int argc, char** argv)
{
    if (argc > 2) {
        std::cerr << "Usage: app [solution]\n";
        return 2;
    }

    demo::MemoryAttemptRepository attempts;
    demo::SubmissionService service(attempts);
    return demo::RunCli(service, argc == 2 ? argv[1] : "answer");
}
