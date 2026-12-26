#include <vigine/unittest/unittest.h>

#include <filesystem>
#include <mutex>
#include <system_error>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace
{
long long thisProcess()
{
#ifdef _WIN32
    return static_cast<long long>(::GetCurrentProcessId());
#else
    return static_cast<long long>(::getpid());
#endif
}

#ifdef _WIN32
// Windows tells a junction from a folder by its attribute alone: the standard library calls it a
// folder.
bool removedAsALink(const std::filesystem::path &made)
{
    const DWORD attributes = ::GetFileAttributesW(made.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0)
    {
        return false;
    }
    if ((attributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
    {
        ::RemoveDirectoryW(made.c_str());
    } else
    {
        ::DeleteFileW(made.c_str());
    }
    return true;
}
#else
bool removedAsALink(const std::filesystem::path &made)
{
    std::error_code failure;
    if (std::filesystem::symlink_status(made, failure).type() !=
        std::filesystem::file_type::symlink)
    {
        return false;
    }
    std::filesystem::remove(made, failure);
    return true;
}
#endif

// Only a real folder is walked into: a link or a junction goes itself and what it points at stays.
void removeWhatWasMade(const std::filesystem::path &made)
{
    if (removedAsALink(made))
    {
        return;
    }
    std::error_code failure;
    const std::filesystem::file_type kind = std::filesystem::symlink_status(made, failure).type();
    if (kind == std::filesystem::file_type::directory)
    {
        std::vector<std::filesystem::path> inside;
        for (std::filesystem::directory_iterator entry(made, failure), last;
             !failure && entry != last; entry.increment(failure))
        {
            inside.push_back(entry->path());
        }
        for (const std::filesystem::path &one : inside)
        {
            removeWhatWasMade(one);
        }
    }
    if (kind == std::filesystem::file_type::directory ||
        kind == std::filesystem::file_type::regular)
    {
        std::filesystem::permissions(made, std::filesystem::perms::owner_all,
                                     std::filesystem::perm_options::add, failure);
    }
    std::filesystem::remove(made, failure);
}
} // namespace

namespace vigine::unittest::detail
{
ScratchPaths::ScratchPaths() : _asker(thisProcess()) {}

ScratchPaths::~ScratchPaths()
{
    // A child that was forked from the program holds a copy of the list; the paths are the parent's
    // to remove.
    if (thisProcess() != _asker)
    {
        return;
    }
    for (const std::filesystem::path &given : _given)
    {
        removeWhatWasMade(given);
    }
}

void ScratchPaths::note(const std::filesystem::path &given)
{
    const std::lock_guard<std::mutex> lock(_mutex);
    _given.push_back(given);
}

ScratchPaths &scratchPaths()
{
    static ScratchPaths held;
    return held;
}
} // namespace vigine::unittest::detail
