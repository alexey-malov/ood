#include "demo/cli.hpp"
#include "demo/memory_attempt_repository.hpp"

int main()
{
    demo::MemoryAttemptRepository attempts;
    attempts.SaveAttempt();
    demo::PrintAttemptCount(attempts.Count());
}
