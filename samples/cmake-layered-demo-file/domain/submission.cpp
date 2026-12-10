#include "demo/submission.hpp"

namespace demo {

bool CanSubmit(std::string_view solution)
{
    return !solution.empty();
}

}
