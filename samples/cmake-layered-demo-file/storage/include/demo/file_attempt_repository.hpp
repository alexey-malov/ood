#pragma once

#include "demo/attempt_repository.hpp"

#include <filesystem>

namespace demo {

class FileAttemptRepository final : public AttemptRepository {
public:
    explicit FileAttemptRepository(std::filesystem::path path);

    void SaveAttempt() override;
    int Count() const override;

private:
    std::filesystem::path path_;
    int count_;
};

}
