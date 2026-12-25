// okrt-package --- libokrt's two packages, from one architecture's build of it.
//
//   okrt-package --objects <list> --database <compile_commands.json> --library <libokrt-N.okso>
//                --resolution <resolution.json> --ar <llvm-ar> --arch <arch> --root <libokrt> --out <directory>
//   okrt-package merge <out> <directory>...      those of several architectures as one
//
//   <out>/libokrt/       what runs programs: lib/<arch>/libokrt-N.okso
//   <out>/libokrt-dev/   what builds them: include/, share/libc++/, lib/<arch>-openkal/{libokrt.a, libokrt_image.a,
//                        libokrt-N.okso} and mcpp.toml
//
// What an architecture has of its own is beneath its name, and the rest is the same bytes in every
// build, so the packages of several architectures are their trees put into one another.
//
// The objects are those of the link that made the shared library, so that both forms are one compile
// of one source. Each belongs to the package its source is in:
//
//   openkal-musl, openkal-llvm-runtime, the allocator, libokrt    libokrt.a
//   of these: the entry, src/image.c, the compiler's routines     libokrt_image.a as well, which is what an
//                                                                 image holds itself where it shares the library
//   openkal and the platform                                      neither: interfaces and the image's notes
//
// Their names are exported by the library that is linked of them; in an archive they are the image's own.
import std;
import nlohmann.json;
import mcpplibs.os.process;

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace {

struct failure : std::runtime_error { using std::runtime_error::runtime_error; };

std::string text_of(const fs::path& at) {
    std::ifstream in(at, std::ios::binary);
    if (!in) throw failure(std::format("{} cannot be read", at.generic_string()));
    return {std::istreambuf_iterator<char>(in), {}};
}

void write(const fs::path& at, std::string_view text) {
    fs::create_directories(at.parent_path());
    std::ofstream out(at, std::ios::binary | std::ios::trunc);
    out << text;
    if (!out.flush()) throw failure(std::format("{} cannot be written", at.generic_string()));
}

// A file that is there already has to be the same one: two sources of one name is a mistake of this tool.
void place(const fs::path& from, const fs::path& to) {
    const auto text = text_of(from);
    if (fs::exists(to) && text_of(to) != text)
        throw failure(std::format("{} is there already and differs from {}", to.generic_string(), from.generic_string()));
    write(to, text);
}

struct Options {
    fs::path objects, database, library, resolution, ar, root, out;
    std::string arch;
};

Options options(int argc, char** argv) {
    std::map<std::string, std::string> given;
    for (int i = 1; i + 1 < argc; i += 2) given[argv[i]] = argv[i + 1];
    const auto of = [&](std::string_view name) {
        const auto it = given.find(std::string("--") + std::string(name));
        if (it == given.end()) throw failure(std::format("--{} is not given", name));
        return it->second;
    };
    return {of("objects"), of("database"), of("library"), of("resolution"), of("ar"), of("root"), of("out"), of("arch")};
}

// Where the packages this library consists of are.
struct Sources { fs::path musl, runtime, allocator, root; };

Sources sources(const json& resolution, const fs::path& root) {
    std::map<std::string, fs::path> at;
    for (const auto& entry : resolution.at("graph").at("packages"))
        at[entry.at("package").at("name")] = entry.at("manifest_dir").get<std::string>();
    const auto of = [&](std::string name) {
        const auto it = at.find(name);
        if (it == at.end()) throw failure(std::format("{} is no package of this build", name));
        return fs::canonical(it->second);
    };
    return {of("openkal-musl"), of("openkal-llvm-runtime"), of("mimalloc"), fs::canonical(root)};
}

bool within(const fs::path& file, const fs::path& directory) {
    return std::ranges::mismatch(directory, file).in1 == directory.end();
}

// --- the archives ------------------------------------------------------------------------

struct Objects { std::vector<std::string> library, image; };

Objects sorted_out(const Options& o, const Sources& s) {
    std::map<fs::path, fs::path> source;
    for (const auto& unit : json::parse(text_of(o.database))) {
        const fs::path at = unit.at("output").get<std::string>(), directory = unit.at("directory").get<std::string>();
        source[(at.is_absolute() ? at : directory / at).lexically_normal()] = fs::weakly_canonical(directory / fs::path(unit.at("file").get<std::string>()));
    }
    Objects out;
    std::istringstream list(text_of(o.objects));
    for (std::string line; std::getline(list, line);) {
        if (line.empty()) continue;
        const auto unit = source.find(fs::path(line).lexically_normal());
        if (unit == source.end()) continue;                         // the platform's: the notes of the image
        const auto& file = unit->second;
        const bool own = within(file, s.root / "src");
        if (!own && !within(file, s.musl) && !within(file, s.runtime) && !within(file, s.allocator)) continue;
        out.library.push_back(line);
        const auto name = file.generic_string();
        if (own || file == s.musl / "port/src/image/okm_entry.c" || name.contains("/compiler-rt/lib/builtins/") || name.contains("/outline-atomics/"))
            out.image.push_back(line);
    }
    if (out.library.empty() || out.image.empty()) throw failure("the link names no object of the library");
    return out;
}

// What the runner finds in an image by its name: the C library's part in a snapshot of what an image's
// initialisers compute (openkal-image docs/snapshot.md).
constexpr std::string_view read_by_the_runner[] = {"__okrun_snapshot", "__okrun_snapshot_start"};

template <class T>
T word(std::string_view bytes, std::size_t at) {
    if (at + sizeof(T) > bytes.size()) throw failure("an object ends within its tables");
    T value;
    std::memcpy(&value, bytes.data() + at, sizeof value);
    return value;
}

// An object whose definitions are of the image that holds them: none is exported, and none is kept by a link
// because it could be. It is a byte of each symbol, and where a table and its fields are is the class's.
std::string of_the_image(std::string object) {
    if (!object.starts_with("\x7f" "ELF")) throw failure("the library consists of ELF objects");
    const bool wide = object[4] == 2;
    const auto address = [&](std::size_t in64, std::size_t in32) {
        return wide ? static_cast<std::size_t>(word<std::uint64_t>(object, in64)) : word<std::uint32_t>(object, in32);
    };
    const std::size_t sections = address(40, 32), each = word<std::uint16_t>(object, wide ? 58 : 46), count = word<std::uint16_t>(object, wide ? 60 : 48);
    if (count == 0) throw failure("an object has more sections than its header counts");
    const auto field = [&](std::size_t section, std::size_t in64, std::size_t in32) {
        const auto at = sections + section * each;
        return address(at + in64, at + in32);
    };
    for (std::size_t section = 0; section < count; ++section) {
        if (word<std::uint32_t>(object, sections + section * each + 4) != 2) continue;          // SHT_SYMTAB
        const auto table = field(section, 24, 16), end = table + field(section, 32, 20), entry = field(section, 56, 36);
        const auto names = field(word<std::uint32_t>(object, sections + section * each + (wide ? 40 : 24)), 24, 16);
        for (auto symbol = table; symbol < end; symbol += entry) {
            const auto info = symbol + (wide ? 4 : 12);
            const bool local = static_cast<unsigned char>(object[info]) >> 4 == 0, defined = word<std::uint16_t>(object, info + 2) != 0;
            const std::string_view name = object.c_str() + names + word<std::uint32_t>(object, symbol);
            if (!local && defined && !std::ranges::contains(read_by_the_runner, name)) object[info + 1] = static_cast<char>((object[info + 1] & ~3) | 2);   // STV_HIDDEN
        }
    }
    return object;
}

// Made anew: `q' keeps members of one name apart, and adds to an archive that is there.
void archive(const fs::path& ar, const fs::path& at, const std::vector<std::string>& objects) {
    auto members = at;
    members += ".members";
    std::string words;
    for (std::size_t i = 0; i < objects.size(); ++i) {
        const auto member = members / std::to_string(i) / fs::path(objects[i]).filename();
        write(member, of_the_image(text_of(objects[i])));
        words += std::format("\"{}\"\n", member.string());
    }
    auto list = at;
    list += ".rsp";
    write(list, words);
    fs::remove(at);
    mcpplibs::os::process::spawn_options run;
    run.program = ar.string();
    run.args = {"qcsD", at.string(), "@" + list.string()};
    const auto ended = mcpplibs::os::process::run(std::move(run));
    if (!ended) throw failure(std::format("{} cannot be started", ar.generic_string()));
    if (!ended->status.success()) throw failure(std::format("{} failed: {}", ar.generic_string(), ended->err));
    fs::remove(list);
    fs::remove_all(members);
}

// --- the headers -------------------------------------------------------------------------

bool header(const fs::path& at) {
    const auto x = at.extension();
    return x == ".h" || x.empty() || x == ".hpp" || x == ".modulemap";
}

void headers(const fs::path& from, const fs::path& to, std::initializer_list<std::string_view> without = {}) {
    for (const auto& e : fs::recursive_directory_iterator(from)) {
        const auto name = e.path().lexically_relative(from).generic_string();
        if (e.is_regular_file() && header(e.path()) && !std::ranges::contains(without, name)) place(e.path(), to / name);
    }
}

// The first directory that has a header is the one a compiler finds it in; the others' are not copied.
void bits(std::initializer_list<fs::path> from, const fs::path& to) {
    std::set<std::string> taken;
    for (const auto& directory : from)
        for (const auto& e : fs::directory_iterator(directory / "bits"))
            if (header(e.path()) && taken.insert(e.path().filename().string()).second) place(e.path(), to / "bits" / e.path().filename());
}

// --- the manifest ------------------------------------------------------------------------

// The lines of a manifest from `begin' to the next line that is `end', without comments.
std::string part(const std::string& manifest, std::string_view begin, const std::function<bool(std::string_view)>& end) {
    std::istringstream in(manifest);
    std::string out;
    bool on = false;
    for (std::string line; std::getline(in, line);) {
        if (!on && !line.starts_with(begin)) continue;
        if (on && end(line)) return out;
        on = true;
        if (!line.empty() && line[line.find_first_not_of(' ') == std::string::npos ? 0 : line.find_first_not_of(' ')] != '#') out += line + "\n";
    }
    return out;
}

// What the C library and the C++ library state of themselves is stated again, in their words.
std::string manifest(const Sources& s) {
    const auto table = [](std::string_view line) { return line.starts_with('['); };
    const auto musl = text_of(s.musl / "mcpp.toml"), runtime = text_of(s.runtime / "mcpp.toml");
    auto text = text_of(s.root / "package/libokrt-dev.toml");
    const std::pair<std::string_view, std::string> said[] = {
        {"@c-abi@", part(musl, "[c-abi]", table)},
        {"@c-abi-absent@", part(musl, "[c-abi-absent]", table)},
    };
    for (const auto& [mark, words] : said) {
        const auto at = text.find(mark);
        if (at == std::string::npos || words.empty()) throw failure(std::format("{} has no place or no words", mark));
        text.replace(at, mark.size(), words.substr(0, words.find_last_not_of('\n') + 1));
    }
    return text;
}

// --- the packages ------------------------------------------------------------------------

void licences(const Sources& s, const fs::path& to) {
    place(s.root / "LICENSE", to / "libokrt.txt");
    place(s.musl / "musl/COPYRIGHT", to / "musl.txt");
    place(s.runtime / "llvm/LICENSE.TXT", to / "llvm.txt");
    for (const auto& e : fs::recursive_directory_iterator(s.allocator))
        if (e.path().filename() == "LICENSE" && e.is_regular_file()) { place(e.path(), to / "mimalloc.txt"); return; }
    throw failure("the allocator has no licence");
}

void contents(const fs::path& of) {
    std::map<std::string, std::uintmax_t> files;
    for (const auto& e : fs::recursive_directory_iterator(of))
        if (e.is_regular_file()) files[e.path().lexically_relative(of).generic_string()] = e.file_size();
    std::string list;
    for (const auto& [name, size] : files) list += std::format("{:>9}  {}\n", size, name);
    write(of / "contents.txt", list);
}

void packages(const Options& o) {
    const auto s = sources(json::parse(text_of(o.resolution)), o.root);
    fs::remove_all(o.out);
    const auto runs = o.out / "libokrt", builds = o.out / "libokrt-dev", libraries = builds / "lib" / (o.arch + "-openkal");

    const auto objects = sorted_out(o, s);
    archive(o.ar, libraries / "libokrt.a", objects.library);
    licences(s, runs / "licenses");
    // i386 has the static form alone (docs/abi.md).
    if (o.arch != "i686") {
        archive(o.ar, libraries / "libokrt_image.a", objects.image);
        place(o.library, libraries / o.library.filename());
        place(o.library, runs / "lib" / o.arch / o.library.filename());
    }

    const auto include = builds / "include";
    const auto machine = o.arch == "i686" ? std::string("i386") : o.arch;
    headers(s.musl / "musl/include", include);
    headers(s.musl / "port/include", include / "okm", {"syscall_arch.h", "pthread_arch.h"});    // the library's own
    bits({s.musl / "musl-generated" / (o.arch == "i686" ? machine + "-none" : machine + "-openkal"), s.musl / "musl/arch" / machine, s.musl / "musl/arch/generic"},
         include / o.arch);
    headers(s.runtime / "llvm/libcxx/include", include / "c++/v1");
    headers(s.runtime / "llvm-generated/generic", include / "c++/v1");
    headers(s.runtime / "llvm/libcxxabi/include", include / "c++/v1");
    headers(s.runtime / "port/include", include / "c++/port");
    headers(s.runtime / "port/include-image", include / "c++/port");
    headers(s.runtime / "llvm/libunwind/include", include / "unwind");

    const auto modules = builds / "share/libc++";
    for (const auto* name : {"std.cppm", "std.compat.cppm"}) place(s.runtime / "llvm-generated" / name, modules / name);
    for (const auto* directory : {"std", "std.compat"})
        for (const auto& e : fs::directory_iterator(s.runtime / "llvm/libcxx/modules" / directory)) place(e.path(), modules / directory / e.path().filename());

    write(builds / "mcpp.toml", manifest(s));
    licences(s, builds / "licenses");
    contents(o.out);
}

void merge(const fs::path& out, std::span<char* const> trees) {
    fs::remove_all(out);
    for (const fs::path tree : trees)
        for (const auto& e : fs::recursive_directory_iterator(tree))
            if (const auto name = e.path().lexically_relative(tree); e.is_regular_file() && name != "contents.txt") place(e.path(), out / name);
    contents(out);
}

}  // namespace

int main(int argc, char** argv) {
    try {
        if (argc > 3 && std::string_view(argv[1]) == "merge") merge(argv[2], std::span(argv + 3, argv + argc));
        else packages(options(argc, argv));
        return 0;
    } catch (const std::exception& e) {
        std::println(std::cerr, "okrt-package: {}", e.what());
        return 1;
    }
}
