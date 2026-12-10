#include "demo/file_attempt_repository.hpp"

#include <fstream>
#include <limits>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace demo {
namespace {

int ReadCount(const std::filesystem::path& path)
{
    std::ifstream input(path);
    if (!input) {
        if (!std::filesystem::exists(path)) {
            return 0;
        }
        throw std::runtime_error("Cannot open " + path.string());
    }

    input >> std::ws;
    if (input.eof() && !input.bad()) {
        return 0;
    }

    int count = 0;
    if (!(input >> count) || count < 0) {
        throw std::runtime_error("Invalid attempt count in " + path.string());
    }

    input >> std::ws;
    if (!input.eof() || input.bad()) {
        throw std::runtime_error("Invalid attempt count in " + path.string());
    }
    return count;
}

}

FileAttemptRepository::FileAttemptRepository(std::filesystem::path path)
    : path_(std::move(path))
    , count_(ReadCount(path_))
{
}

void FileAttemptRepository::SaveAttempt()
{
    if (count_ == std::numeric_limits<int>::max()) {
        throw std::overflow_error("Attempt count is too large");
    }
    const int next_count = count_ + 1;

    auto temporary = path_;
    temporary += ".tmp";
    if (std::filesystem::exists(std::filesystem::symlink_status(temporary))) {
        throw std::runtime_error("Temporary file already exists: " + temporary.string());
    }

    // Сначала полностью записываем новое значение, затем заменяем файл счётчика.
    try {
        std::ofstream output(temporary);
        if (!output) {
            throw std::runtime_error("Cannot open " + temporary.string());
        }
        output << next_count << '\n';
        output.close();
        if (!output) {
            throw std::runtime_error("Cannot write " + temporary.string());
        }
        std::filesystem::rename(temporary, path_);
    } catch (...) {
        std::error_code cleanup_error;
        std::filesystem::remove(temporary, cleanup_error);
        throw;
    }

    count_ = next_count;
}

int FileAttemptRepository::Count() const
{
    return count_;
}

}
