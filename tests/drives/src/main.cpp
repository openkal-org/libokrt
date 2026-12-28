// A name beneath one drive, met while the working directory is on another, stays on its drive when a program takes it
// apart and puts it together again (openkal-llvm-runtime 0.23.1). `C:' is the drive's root only with the separator
// after it; standing alone it is an ordinary name, and the root directory appended to it must not replace it. It ends
// with the line `-- failures: 0 --' where all of it holds.
#include <cstdio>
#include <filesystem>
#include <string>

namespace fs = std::filesystem;

static int g_failures;

static void check(bool held, const char* what) {
    std::printf("  %s %s\n", held ? "ok  " : "FAIL", what);
    std::fflush(stdout);
    if (!held) ++g_failures;
}

static std::string rebuilt(const fs::path& name) {
    fs::path out;
    for (const auto& element : name) out /= element;
    return out.string();
}

int main() {
    check(rebuilt("D:/work/a.txt") == "D:/work/a.txt", "a name on another drive keeps it when rebuilt from its elements");
    check(rebuilt("C:\\Users\\x") == "C:\\Users/x", "with either separator beneath the drive");
    check((fs::path("C:") / "/").string() == "C:/" && fs::path("D:").append(std::string("/a")).string() == "D:/a",
          "a drive and a rooted name after it are that drive");
    check(rebuilt("/a/b") == "/a/b" && rebuilt("D:x/y") == "D:x/y", "and names without a rooted drive are as they were");
    std::printf("-- failures: %d --\n", g_failures);
    return g_failures != 0;
}
