#pragma once

#include <string_view>

namespace demo {

class SubmissionService;

int RunCli(SubmissionService& service, std::string_view solution);

}
