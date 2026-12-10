#include "demo/cli.hpp"
#include "demo/file_attempt_repository.hpp"
#include "demo/submission_service.hpp"

#include <exception>
#include <iostream>

int main(int argc, char** argv)
{
    if (argc > 2) {
        std::cerr << "Usage: app [solution]\n";
        return 2;
    }

    try {
        demo::FileAttemptRepository attempts("attempts.txt");
        demo::SubmissionService service(attempts);
        return demo::RunCli(service, argc == 2 ? argv[1] : "answer");
    } catch (const std::exception& error) {
        std::cerr << "Storage error: " << error.what() << '\n';
        return 2;
    }
}
