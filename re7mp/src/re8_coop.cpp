// (12.31, 29 Nov) See re8_coop.hpp: the Resident Evil 8 tab's logic (which package, a checked download, unpacking, the Linux install script), no window in it.
#include "re8_coop.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>

#include "game_locator.hpp"
#include "steam_api.hpp"
#include "zip_extract.hpp"

namespace re7mp {

namespace fs = std::filesystem;

namespace {

std::string lower_of(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
bool ends_with_text(const std::string& s, const std::string& tail) {
    return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}
bool has_text(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }

// A name that says "this one is for Linux / the Steam Deck" (compared in lower case).
bool names_linux(const std::string& n) {
    return has_text(n, "linux") || has_text(n, "steamos") || has_text(n, "steamdeck") || has_text(n, "steam-deck") || has_text(n, "steam_deck");
}
bool names_source(const std::string& n) { return has_text(n, "source") || has_text(n, "-src") || has_text(n, "_src"); }
// A name that says it is the mod's own file ("village-coop-v0.3.zip"), as opposed to some other zip a release may carry.
bool names_the_mod(const std::string& n) { return has_text(n, "coop") || has_text(n, "village") || has_text(n, "re8"); }
bool is_tarball(const std::string& n) { return ends_with_text(n, ".tar.gz") || ends_with_text(n, ".tgz"); }

std::string asset_list(const ReleaseInfo& rel) {
    std::string out;
    int shown = 0;
    for (const auto& a : rel.assets) {
        if (shown == 6) {
            out += ", ...";
            break;
        }
        out += (shown++ ? ", " : "") + a.name;
    }
    return out.empty() ? "no files" : out;
}

std::string text_of(const std::vector<uint8_t>& body) { return std::string(body.begin(), body.end()); }

}  // namespace

const char* host_os_label(HostOs os) { return os == HostOs::Linux ? "Linux / SteamOS" : "Windows"; }

bool parse_host_os(const std::string& text, HostOs& out) {
    std::string t = lower_of(text);
    while (!t.empty() && std::isspace(static_cast<unsigned char>(t.back()))) t.pop_back();
    size_t b = 0;
    while (b < t.size() && std::isspace(static_cast<unsigned char>(t[b]))) ++b;
    t = t.substr(b);
    if (t == "windows" || t == "win" || t == "win64") {
        out = HostOs::Windows;
        return true;
    }
    if (t == "linux" || t == "steamos" || t == "steam deck" || t == "steamdeck" || t == "deck" || t == "proton" || t == "wine") {
        out = HostOs::Linux;
        return true;
    }
    return false;
}

Re8Pick choose_re8_asset(const ReleaseInfo& rel, HostOs os) {
    Re8Pick pick;
    const std::string which = rel.tag.empty() ? std::string("This release") : "Release " + rel.tag;
    if (os == HostOs::Linux) {
        const ReleaseAsset* best = nullptr;
        for (const auto& a : rel.assets) {  // a .tar.gz / .tgz that says linux / steamos; the first one wins
            const std::string n = lower_of(a.name);
            if (names_linux(n) && is_tarball(n) && !names_source(n)) {
                best = &a;
                break;
            }
        }
        if (best) {
            pick.ok = true;
            pick.asset = *best;
            return pick;
        }
        pick.why = which + " has no Linux / SteamOS package (a .tar.gz with \"linux\" in its name). It has: " + asset_list(rel) +
                   ". Look on the releases page for a newer one.";
        return pick;
    }
    const ReleaseAsset* best = nullptr;
    for (const auto& a : rel.assets) {  // a .zip that is not the Linux one and not source code; one that names the mod ("coop", "village", "re8") is preferred
        const std::string n = lower_of(a.name);
        if (!ends_with_text(n, ".zip") || names_linux(n) || names_source(n)) continue;
        if (!best || (names_the_mod(n) && !names_the_mod(lower_of(best->name)))) best = &a;
    }
    if (best) {
        pick.ok = true;
        pick.asset = *best;
        return pick;
    }
    pick.why = which + " has no Windows package (a .zip). It has: " + asset_list(rel) + ".";
    return pick;
}

bool fetch_re8_release(HttpClient& http, ReleaseInfo& out, std::string& err) {
    std::string first_err;
    for (const char* url : {kRe8ReleaseApi, kRe8ReleaseListApi}) {  // no "latest" when every release is a pre-release: then the newest of the list
        std::vector<uint8_t> body;
        std::string e;
        std::vector<ReleaseInfo> list;
        if (http.get(url, body, e, nullptr) && parse_release_list(text_of(body), list, e) && !list.empty()) {
            out = list.front();
            return true;
        }
        if (first_err.empty()) first_err = e.empty() ? std::string("GitHub has no release of it") : e;
    }
    err = "Could not read the newest Resident Evil 8 co-op release from GitHub: " + first_err;
    return false;
}

// (13.9991) One line of GitHub's markup as plain words: **bold**, `code` and [words](link) keep only their words.
static std::string plain_line(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s.compare(i, 2, "**") == 0) {
            ++i;
            continue;
        }
        if (s[i] == '`') continue;
        if (s[i] == '[') {
            const size_t mid = s.find("](", i + 1);
            const size_t end = mid == std::string::npos ? std::string::npos : s.find(')', mid + 2);
            if (end != std::string::npos && s.find('[', i + 1) > mid) {
                out += plain_line(s.substr(i + 1, mid - i - 1));
                i = end;
                continue;
            }
        }
        out += s[i];
    }
    return out;
}

std::string plain_release_notes(const std::string& markdown) {
    std::string joined;           // bold text and links can run over a line's end, so the lines are joined before the markup is taken out
    std::vector<std::string> lines;
    bool open = false;            // the last line can go on in the next one
    size_t at = 0;
    while (at < markdown.size()) {
        size_t nl = markdown.find('\n', at);
        if (nl == std::string::npos) nl = markdown.size();
        std::string l = markdown.substr(at, nl - at);
        at = nl + 1;
        while (!l.empty() && std::isspace(static_cast<unsigned char>(l.back()))) l.pop_back();
        size_t lead = 0;
        while (lead < l.size() && (l[lead] == ' ' || l[lead] == '\t')) ++lead;
        l.erase(0, lead);
        if (l.empty()) {
            if (!lines.empty() && !lines.back().empty()) lines.emplace_back();
            open = false;
            continue;
        }
        const size_t hashes = l.find_first_not_of('#');
        if (hashes != std::string::npos && hashes > 0 && hashes <= 6 && l[hashes] == ' ') {
            lines.push_back(l.substr(hashes + 1));
            open = false;
        } else if (l.size() > 2 && (l[0] == '-' || l[0] == '*') && l[1] == ' ') {
            lines.push_back(std::string(lead >= 2 ? "    " : "") + "\xE2\x80\xA2 " + l.substr(2));
            open = true;
        } else if (open) {
            lines.back() += " " + l;
        } else {
            lines.push_back(l);
            open = true;
        }
    }
    while (!lines.empty() && lines.back().empty()) lines.pop_back();
    for (const auto& l : lines) joined += (joined.empty() ? "" : "\r\n") + plain_line(l);
    return joined;
}

std::string re8_news_title(const std::string& tag) { return tag.empty() ? std::string("What's new:") : "What's new in " + tag + ":"; }

std::string re8_news_text(const std::string& tag, const std::string& notes, const std::string& error, bool checking) {
    const std::string plain = plain_release_notes(notes);
    if (!plain.empty()) return plain;  // an earlier answer stays while a new look runs or fails
    if (checking) return "Reading the newest release notes from GitHub...";
    if (!error.empty()) return "The release notes could not be read from GitHub. Press Check now to try again.";
    if (tag.empty()) return "Press Check now to read the newest release notes from GitHub.";
    return "This release has no notes.";
}

bool re8_url_ok(const std::string& url) {
    static const std::string prefix = "https://github.com/xxcroissantxx/re8-coop/releases/download/";  // compared in lower case
    return url_is_github(url) && lower_of(url).compare(0, prefix.size(), prefix) == 0;
}

bool download_re8_asset(HttpClient& http, const ReleaseAsset& asset, HostOs os, std::vector<uint8_t>& bytes, std::string& err, const Progress& progress) {
    bytes.clear();
    if (!re8_url_ok(asset.url)) {
        err = "the download link is not one of RE8-coop's own release files, so it was not followed";
        return false;
    }
    if (!http.get(asset.url, bytes, err, progress)) {
        bytes.clear();
        return false;
    }
    if (bytes.empty()) {
        err = "the download was empty";
        return false;
    }
    if (asset.size != 0 && bytes.size() != asset.size) {
        err = "GitHub lists " + std::to_string(asset.size) + " bytes for " + asset.name + " but " + std::to_string(bytes.size()) + " came (cut off?). Try again";
        bytes.clear();
        return false;
    }
    const bool looks_right = os == HostOs::Linux ? (bytes.size() > 2 && bytes[0] == 0x1f && bytes[1] == 0x8b) : (bytes.size() > 4 && bytes[0] == 'P' && bytes[1] == 'K');
    if (!looks_right) {
        err = asset.name + " is not " + (os == HostOs::Linux ? "a .tar.gz file" : "a .zip file") + " (a web page instead? check the internet connection)";
        bytes.clear();
        return false;
    }
    return true;
}

bool extract_zip_to(const std::vector<uint8_t>& zip, const fs::path& dest, std::vector<std::string>& names, std::string& err) {
    names.clear();
    std::vector<ZipEntry> entries;
    if (!zip_list(zip, entries, err)) return false;
    for (const auto& e : entries) {  // every name is checked first: one that could leave the folder stops the whole unpacking
        if (!e.is_dir && zip_safe_name(e.name).empty()) {
            err = "the package has a file name that is not allowed (\"" + e.name + "\"), so nothing was unpacked";
            return false;
        }
    }
    std::error_code ec;
    fs::create_directories(dest, ec);
    if (ec) {
        err = "could not make the folder " + dest.u8string() + ": " + ec.message();
        return false;
    }
    for (const auto& e : entries) {
        if (e.is_dir) continue;
        const std::string safe = zip_safe_name(e.name);
        std::vector<uint8_t> data;
        if (!zip_read(zip, e, data, 64ull * 1024 * 1024, err)) return false;
        const fs::path file = dest / fs::u8path(safe);
        fs::create_directories(file.parent_path(), ec);
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        if (out) out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
        if (!out) {
            err = "could not write " + file.u8string() + " (is the folder write-protected?)";
            return false;
        }
        names.push_back(safe);
    }
    return true;
}

std::string find_in_names(const std::vector<std::string>& names, const std::string& want) {
    std::string best;
    for (const auto& n : names) {
        if (!zip_name_is(n, want)) continue;
        if (best.empty() || n.size() < best.size()) best = n;
    }
    return best;
}

std::string safe_folder_name(const std::string& text) {
    std::string out;
    for (const char c : text) {
        const unsigned char u = static_cast<unsigned char>(c);
        out += (std::isalnum(u) || c == '.' || c == '-' || c == '_') ? c : '_';
    }
    while (!out.empty() && out.front() == '.') out.erase(out.begin());  // never "." or ".."
    return out.empty() ? std::string("release") : out;
}

bool is_steam_id64(const std::string& text) {
    if (text.size() != 17 || text.compare(0, 7, "7656119") != 0) return false;
    return std::all_of(text.begin(), text.end(), [](char c) { return c >= '0' && c <= '9'; });
}

std::string cmd_safe_game_dir(const std::string& game_dir) {
    std::string d = game_dir;
    while (!d.empty() && (d.back() == '\\' || d.back() == '/' || d.back() == ' ')) d.pop_back();  // a closing \ would eat the closing quote of -GameDir "..."
    size_t b = 0;
    while (b < d.size() && d[b] == ' ') ++b;
    d = d.substr(b);
    if (d.empty()) return {};
    for (const char c : d) {
        if (c == '"' || c == '%' || c == '&' || c == '^' || c == '!' || c == '|' || c == '<' || c == '>' || static_cast<unsigned char>(c) < 32) return {};  // cmd.exe would read it as something else
    }
    return d;
}

std::string windows_installer_args(const std::string& friend_id, const std::string& game_dir) {
    std::string out = is_steam_id64(friend_id) ? "-FriendId " + friend_id : std::string();
    const std::string dir = cmd_safe_game_dir(game_dir);
    if (!dir.empty()) out += std::string(out.empty() ? "" : " ") + "-GameDir \"" + dir + "\"";
    return out;
}

std::string sh_quote(const std::string& text) {
    std::string out = "'";
    for (const char c : text) {
        if (c == '\'') out += "'\\''";
        else out += c;
    }
    return out + "'";
}

std::string unix_to_wine_path(const std::string& unix_path) {
    if (unix_path.empty() || unix_path[0] != '/') return unix_path;
    std::string out = "Z:";
    for (const char c : unix_path) out += c == '/' ? '\\' : c;
    return out;
}

namespace {
// (12.32, 2 Dec) The owner's notes: "the installer for Linux cant detect the game properly". When this program has no folder to hand over (Detect found nothing, or the folder is not on
// the Linux drive), the script looks for the game itself, with the system's own tools (no Wine in the way): Steam's folders (the usual places, and every library in their
// libraryfolders.vdf, old and new format), then the drives mounted under /run/media, /media and /mnt (the Steam Deck's SD card is one of them). It prints the first folder that holds re8.exe.
const char* const kFindGameSh = R"SH(re8_find_game() {
  libs=""
  data="${XDG_DATA_HOME:-$HOME/.local/share}"
  for steam in "$data/Steam" "$HOME/.local/share/Steam" "$HOME/.steam/steam" "$HOME/.steam/root" "$HOME/.steam/debian-installation" "$HOME/.var/app/com.valvesoftware.Steam/.local/share/Steam" "$HOME/.var/app/com.valvesoftware.Steam/data/Steam" "$HOME/snap/steam/common/.local/share/Steam" /home/deck/.local/share/Steam; do
    [ -d "$steam/steamapps" ] || continue
    libs="$libs
$steam"
    for vdf in "$steam/steamapps/libraryfolders.vdf" "$steam/config/libraryfolders.vdf"; do
      [ -f "$vdf" ] || continue
      libs="$libs
$(sed -n -e 's/^[[:space:]]*"path"[[:space:]]*"\(.*\)"[[:space:]]*$/\1/p' -e 's/^[[:space:]]*"[0-9][0-9]*"[[:space:]]*"\(\/.*\)"[[:space:]]*$/\1/p' "$vdf")"
    done
  done
  for m in /run/media/* /run/media/*/* /media/* /media/*/* /mnt/* /mnt/*/*; do
    [ -d "$m" ] || continue
    libs="$libs
$m
$m/SteamLibrary"
  done
  printf '%s\n' "$libs" | while IFS= read -r lib; do
    [ -n "$lib" ] || continue
    for d in "$lib"/steamapps/common/*/; do
      if [ -f "${d}re8.exe" ]; then printf '%s\n' "${d%/}"; break 2; fi
    done
  done | head -n 1
}
)SH";
}  // namespace

std::string linux_install_script(const std::string& dir, const std::string& tarball_name, const std::string& friend_id, const std::string& log_name,
                                   const std::string& game_dir_unix) {
    const std::string tar = sh_quote(tarball_name), log = sh_quote(log_name);
    const bool preset = !game_dir_unix.empty() && game_dir_unix[0] == '/';
    const std::string friend_arg = is_steam_id64(friend_id) ? " --friend-id " + friend_id : std::string();
    std::string s;
    s += "#!/bin/sh\n";
    s += "# Written by Molded Together Launcher: unpacks RE8-coop's Linux package and runs its install-linux.sh. All output goes to " + log_name + ".\n";
    s += "cd " + sh_quote(dir) + " || exit 1\n";
    s += "log=\"$PWD/\"" + log + "\n";  // absolute, made before run() goes into the package's folder: the marker at the end must land in the same file
    if (!preset) s += kFindGameSh;      // (12.32) no folder was handed over: the script looks for the game itself
    s += "run() {\n";
    s += "  tar xzf " + tar + " || return 1\n";
    s += "  top=$(tar tzf " + tar + " | sed -e 's|^\\./||' -e '/^$/d' | head -n 1 | cut -d/ -f1)\n";
    s += "  if [ -z \"$top\" ] || [ ! -f \"$top/install-linux.sh\" ]; then echo \"the package has no install-linux.sh\"; return 1; fi\n";
    s += "  cd \"$top\" || return 1\n";
    if (preset) {
        s += "  bash install-linux.sh --yes" + friend_arg + " --game-dir " + sh_quote(game_dir_unix) + "\n";
    } else {
        s += "  gd=$(re8_find_game)\n";
        s += "  if [ -n \"$gd\" ]; then echo \"found Resident Evil Village: $gd\"; else echo \"Resident Evil Village was not found in Steam's folders or on the drives mounted under /run/media, /media and /mnt: the installer looks for it itself\"; fi\n";
        s += "  if [ -n \"$gd\" ]; then bash install-linux.sh --yes" + friend_arg + " --game-dir \"$gd\"; else bash install-linux.sh --yes" + friend_arg + "; fi\n";
    }
    s += "}\n";
    s += "run > \"$log\" 2>&1 < /dev/null\n";
    s += "code=$?\n";
    s += std::string("echo \"") + kRe8DoneMarker + "$code\" >> \"$log\"\n";
    s += "exit $code\n";
    return s;
}

bool parse_linux_done(const std::string& log_text, int& status) {
    const size_t at = log_text.rfind(kRe8DoneMarker);
    if (at == std::string::npos) return false;
    const char* p = log_text.c_str() + at + std::char_traits<char>::length(kRe8DoneMarker);
    char* end = nullptr;
    const long v = std::strtol(p, &end, 10);
    if (end == p) return false;
    status = static_cast<int>(v);
    return true;
}

std::string log_news(const std::string& log_text, size_t& already) {
    if (already > log_text.size()) already = 0;
    const size_t last_nl = log_text.rfind('\n');
    if (last_nl == std::string::npos || last_nl + 1 <= already) return {};
    std::string news = log_text.substr(already, last_nl + 1 - already);
    already = last_nl + 1;
    std::string out, line;
    for (const char c : news) {  // the marker line is not shown: the program says the result itself
        line += c;
        if (c == '\n') {
            if (line.compare(0, std::char_traits<char>::length(kRe8DoneMarker), kRe8DoneMarker) != 0) out += line;
            line.clear();
        }
    }
    return out;
}

// ---- the game folder, and what the installer left in it (12.31, 30 Nov) -----------------------------------------------------------------------------

namespace {
std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return {};
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}
bool is_file_at(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}
std::string with_v(const std::string& v) { return v.empty() || v[0] == 'v' || v[0] == 'V' ? v : "v" + v; }
bool has_digit(const std::string& s) {
    return std::any_of(s.begin(), s.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; });
}
// The research files of a development build (croissant's installer calls them DevFiles and removes them: the save guard among them blocks saving).
const char* const kRe8DevFiles[] = {"coop8_dev.lua", "coop8_probe.lua", "coop8_saveguard.lua", "coop8_flowtrace.lua"};
bool is_dev_script(const std::string& lower_name) {
    for (const char* d : kRe8DevFiles) {
        if (lower_name == d) return true;
    }
    return false;
}
}  // namespace

std::vector<fs::path> steam_library_roots(const fs::path& steam_root, bool vdf_paths_are_unix) {
    std::vector<fs::path> libs{steam_root};
    // (12.32) both places the list has lived in: steamapps/libraryfolders.vdf (every Steam since 2013) and config/libraryfolders.vdf (older ones); a library is listed once
    for (const char* file : {"steamapps/libraryfolders.vdf", "config/libraryfolders.vdf"}) {
        for (const auto& p : parse_library_paths(slurp(steam_root / file))) {
            const fs::path lib = vdf_paths_are_unix ? fs::u8path(unix_to_wine_path(p.generic_string())) : p;
            if (std::find(libs.begin(), libs.end(), lib) == libs.end()) libs.push_back(lib);
        }
    }
    return libs;
}

bool looks_like_re8(const fs::path& dir) { return is_file_at(dir / "re8.exe"); }

std::optional<fs::path> find_re8_in_libraries(const std::vector<fs::path>& libraries) {
    for (const auto& lib : libraries) {
        const fs::path apps = lib / "steamapps";
        const std::string dir = parse_install_dir(slurp(apps / ("appmanifest_" + std::to_string(kRe8SteamAppId) + ".acf")));
        if (!dir.empty() && looks_like_re8(apps / "common" / fs::u8path(dir))) return apps / "common" / fs::u8path(dir);
        if (looks_like_re8(apps / "common" / kRe8GameFolderName)) return apps / "common" / kRe8GameFolderName;  // the usual folder name, in case the manifest is missing
    }
    return std::nullopt;
}

bool wine_to_unix_path(const std::string& wine_path, std::string& unix_path) {
    unix_path.clear();
    if (wine_path.size() < 3 || (wine_path[0] != 'Z' && wine_path[0] != 'z') || wine_path[1] != ':' || (wine_path[2] != '\\' && wine_path[2] != '/')) return false;
    std::string out;
    for (size_t i = 2; i < wine_path.size(); ++i) {
        const char c = wine_path[i] == '\\' ? '/' : wine_path[i];
        if (c == '/' && !out.empty() && out.back() == '/') continue;  // "\\\\" in the middle is one slash
        out += c;
    }
    while (out.size() > 1 && out.back() == '/') out.pop_back();
    if (out.size() < 2) return false;  // "Z:\" alone is the root: never a game folder
    unix_path = out;
    return true;
}

std::vector<std::string> Re8Install::missing() const {
    std::vector<std::string> out;
    if (!refw) out.push_back("dinput8.dll");
    if (!menu) out.push_back("coop8_menu.lua");
    if (!plugin) out.push_back("CoopNet.cs");
    return out;
}

std::string re8_version_in_script(const std::string& lua_text) {
    size_t at = 0;
    while ((at = lua_text.find("VERSION", at)) != std::string::npos) {
        size_t p = at + 7;
        const bool whole_word = at == 0 || !(std::isalnum(static_cast<unsigned char>(lua_text[at - 1])) || lua_text[at - 1] == '_');
        at = p;
        if (!whole_word) continue;
        while (p < lua_text.size() && (lua_text[p] == ' ' || lua_text[p] == '\t')) ++p;
        if (p >= lua_text.size() || lua_text[p] != '=') continue;
        ++p;
        while (p < lua_text.size() && (lua_text[p] == ' ' || lua_text[p] == '\t')) ++p;
        if (p >= lua_text.size() || (lua_text[p] != '"' && lua_text[p] != '\'')) continue;
        const char quote = lua_text[p++];
        const size_t end = lua_text.find(quote, p);
        if (end == std::string::npos || end - p > 24) continue;
        const std::string v = lua_text.substr(p, end - p);
        if (has_digit(v) && v.find('\n') == std::string::npos) return v;
    }
    return {};
}

Re8Install inspect_re8_install(const fs::path& game_dir) {
    Re8Install r;
    r.folder_ok = looks_like_re8(game_dir);
    r.refw = is_file_at(game_dir / "dinput8.dll");
    const fs::path autorun = game_dir / "reframework" / "autorun";
    r.menu = is_file_at(autorun / "coop8_menu.lua");
    r.plugin = is_file_at(game_dir / "reframework" / "plugins" / "source" / "CoopNet.cs");
    std::error_code ec;
    for (fs::directory_iterator it(autorun, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        const std::string name = lower_of(it->path().filename().u8string());
        if (name.compare(0, 6, "coop8_") != 0 || !ends_with_text(name, ".lua")) continue;
        if (is_dev_script(name)) r.dev_files.push_back(name);
        else ++r.scripts;
    }
    if (is_file_at(game_dir / "reframework" / "data" / "coop8_run.lua")) r.dev_files.push_back("coop8_run.lua");
    std::sort(r.dev_files.begin(), r.dev_files.end());
    if (r.menu) r.version = re8_version_in_script(slurp(autorun / "coop8_menu.lua"));
    return r;
}

Re8Compare compare_re8_versions(const std::string& installed, const std::string& newest_tag) {
    if (!has_digit(installed) || !has_digit(newest_tag)) return Re8Compare::Unknown;
    const int c = compare_versions(installed, newest_tag);
    return c < 0 ? Re8Compare::UpdateAvailable : c > 0 ? Re8Compare::Ahead : Re8Compare::UpToDate;
}

std::string describe_re8_install(const std::string& folder_text, const Re8Install& inst, const std::string& last_tag) {
    if (folder_text.empty()) return "No folder picked yet. Click the gear at the top right, then Detect or Browse: it is the folder that contains re8.exe.";
    if (!inst.folder_ok) return "re8.exe is not in that folder. Pick the folder Resident Evil Village is installed in (Detect finds it through Steam).";
    std::string dev;
    if (!inst.dev_files.empty()) {
        dev = " A development file (" + inst.dev_files.front() + ") is in the folder; it can block saving, and Install / update co-op removes it.";
    }
    if (inst.installed()) {
        return "Installed in this folder: co-op " + (inst.version.empty() ? std::string("(version could not be read)") : with_v(inst.version)) + ", " + std::to_string(inst.scripts) +
               " scripts, the network plugin and REFramework." + dev;
    }
    if (inst.partly()) {
        std::string list;
        for (const auto& m : inst.missing()) list += (list.empty() ? "" : ", ") + m;
        return "Only partly installed: " + list + " " + (inst.missing().size() == 1 ? "is" : "are") + " missing. Install / update co-op puts the files back." + dev;
    }
    return "Not installed in this folder yet." +
           (last_tag.empty() ? std::string(" Install / update co-op downloads it and installs it here.")
                             : " (This program installed " + last_tag + " before: that was another folder, or it has been removed.) Install / update co-op installs it here.") + dev;
}

std::string describe_re8_update(const std::string& installed_version, const std::string& newest_tag, const std::string& error, bool checking) {
    if (checking) return "Checking GitHub for the newest release...";
    if (!error.empty()) return "Could not check: " + error;
    if (newest_tag.empty()) return "Not checked yet.";
    switch (compare_re8_versions(installed_version, newest_tag)) {
        case Re8Compare::UpToDate: return "Up to date: " + with_v(installed_version) + " is the newest release.";
        case Re8Compare::UpdateAvailable: return "A newer release is out: " + with_v(newest_tag) + " (you have " + with_v(installed_version) + "). Install / update co-op gets it.";
        case Re8Compare::Ahead: return "You have " + with_v(installed_version) + "; the newest release on GitHub is " + with_v(newest_tag) + ".";
        case Re8Compare::Unknown: break;
    }
    if (installed_version.empty()) return "The newest release is " + with_v(newest_tag) + ". Nothing to compare with yet: Install / update co-op installs it.";
    return "The newest release is " + with_v(newest_tag) + ". The installed version (" + installed_version + ") could not be compared with it.";
}

// ---- finding the game on Linux / SteamOS better, and saying what was looked at (12.32, 2 Dec) -------------------------------------------------------

std::vector<std::string> linux_steam_root_guesses(const std::string& home_in, const std::string& xdg_in) {
    std::string home = home_in, xdg = xdg_in;
    while (home.size() > 1 && home.back() == '/') home.pop_back();
    while (xdg.size() > 1 && xdg.back() == '/') xdg.pop_back();
    std::vector<std::string> out;
    const auto add = [&out](const std::string& path) {
        if (path.empty() || path[0] != '/') return;
        if (std::find(out.begin(), out.end(), path) == out.end()) out.push_back(path);
    };
    if (!xdg.empty() && xdg[0] == '/') add(xdg + "/Steam");
    if (home.empty() || home[0] != '/') home = "/home/deck";  // HOME is not set inside this program: the Steam Deck's own user
    for (const char* rel : {"/.local/share/Steam", "/.steam/steam", "/.steam/root", "/.steam/debian-installation", "/.var/app/com.valvesoftware.Steam/.local/share/Steam",
                            "/.var/app/com.valvesoftware.Steam/data/Steam", "/snap/steam/common/.local/share/Steam"}) {
        add(home + rel);
    }
    return out;
}

std::string environ_value(const std::string& block, const std::string& name) {
    if (name.empty()) return "";
    size_t pos = 0;
    while (pos < block.size()) {
        size_t end = block.find_first_of(std::string(1, '\0') + "\n", pos);  // /proc/self/environ is NUL-separated; a newline-separated copy works too
        if (end == std::string::npos) end = block.size();
        if (end - pos > name.size() && block.compare(pos, name.size(), name) == 0 && block[pos + name.size()] == '=') return block.substr(pos + name.size() + 1, end - pos - name.size() - 1);
        pos = end + 1;
    }
    return "";
}

namespace {
// A home folder that is worth using: an absolute Unix path that is not the root and not Debian's "no home" placeholder; trailing slashes dropped.
bool take_home(std::string path, std::string& out) {
    while (path.size() > 1 && path.back() == '/') path.pop_back();
    if (path.size() < 2 || path[0] != '/' || path == "/nonexistent" || path.find('\0') != std::string::npos || path.find('\n') != std::string::npos) return false;
    out = path;
    return true;
}

// /etc/passwd: "name:x:uid:gid:comment:home:shell". The line whose uid is `uid` wins (that is the real user, whatever Wine calls them); otherwise the line named `name`.
std::string passwd_home(const std::string& passwd, const std::string& uid, const std::string& name) {
    std::string by_name;
    size_t pos = 0;
    while (pos < passwd.size()) {
        size_t nl = passwd.find('\n', pos);
        if (nl == std::string::npos) nl = passwd.size();
        std::string line = passwd.substr(pos, nl - pos);
        pos = nl + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> f;
        size_t from = 0;
        for (;;) {
            const size_t colon = line.find(':', from);
            f.push_back(line.substr(from, colon == std::string::npos ? std::string::npos : colon - from));
            if (colon == std::string::npos) break;
            from = colon + 1;
        }
        if (f.size() < 6) continue;
        if (!uid.empty() && f[2] == uid) return f[5];
        if (by_name.empty() && !name.empty() && f[0] == name) by_name = f[5];
    }
    return by_name;
}
}  // namespace

bool linux_log_noise(const std::string& line) {
    if (line.find("ld.so: object") != std::string::npos && line.find("LD_PRELOAD cannot be preloaded") != std::string::npos) return true;
    if (line.find("skipping destruction (fork without exec?)") != std::string::npos) return true;
    return false;
}

LinuxHome find_linux_home(const LinuxHomeHints& h) {
    LinuxHome r;
    const auto note = [&r](const std::string& text) {
        if (!r.tried.empty()) r.tried += "; ";
        r.tried += text;
    };
    // 1. HOME itself (Wine hides it, but a launcher or the Wine registry may set it)
    if (take_home(h.home_env, r.path)) { r.how = "the HOME setting"; return r; }
    note(h.home_env.empty() ? "HOME is not set (Wine does not hand it to Windows programs)" : "HOME is not a folder path");
    // 2. WINEHOMEDIR, when this Wine offers it: an NT path (\??\Z:\home\name)
    {
        std::string w = h.wine_home_dir;
        for (const char* prefix : {"\\??\\", "\\\\?\\"}) {
            const std::string p = prefix;
            if (w.compare(0, p.size(), p) == 0) { w = w.substr(p.size()); break; }
        }
        std::string unix_path;
        if (!w.empty() && wine_to_unix_path(w, unix_path) && take_home(unix_path, r.path)) { r.how = "Wine's WINEHOMEDIR"; return r; }
        note(w.empty() ? "WINEHOMEDIR is not set" : "WINEHOMEDIR is not on the Linux drive");
    }
    // 3. this process's own Linux environment: Wine strips HOME from the Windows copy, not from /proc/self/environ
    if (take_home(environ_value(h.proc_environ, "HOME"), r.path)) { r.how = "this program's Linux environment (/proc/self/environ)"; return r; }
    note(h.proc_environ.empty() ? "the Linux environment could not be read" : "the Linux environment has no HOME");
    // 4. the user list: the Linux user id from /proc/self/status, then that user's home folder in /etc/passwd (a user name only as the last try: under Proton it is "steamuser")
    {
        std::string uid;
        const size_t at = h.proc_status.find("Uid:");
        if (at != std::string::npos && (at == 0 || h.proc_status[at - 1] == '\n')) {
            size_t p = at + 4;
            while (p < h.proc_status.size() && (h.proc_status[p] == ' ' || h.proc_status[p] == '\t')) ++p;
            while (p < h.proc_status.size() && std::isdigit(static_cast<unsigned char>(h.proc_status[p]))) uid += h.proc_status[p++];
        }
        if (take_home(passwd_home(h.passwd, uid, h.user_name), r.path)) { r.how = uid.empty() ? "the user list (/etc/passwd), by user name" : "the user list (/etc/passwd), by user id " + uid; return r; }
        note(h.passwd.empty() ? "the user list (/etc/passwd) could not be read" : "the user list has no home folder for this user");
    }
    // 5. the folders under /home: the only one, or the Steam Deck's "deck"
    {
        std::vector<std::string> names;
        for (const auto& n : h.home_subfolders) {
            if (!n.empty() && n[0] != '.' && n != "lost+found") names.push_back(n);
        }
        if (names.size() == 1 && take_home("/home/" + names[0], r.path)) { r.how = "the only folder under /home"; return r; }
        if (names.size() > 1 && std::find(names.begin(), names.end(), "deck") != names.end() && take_home("/home/deck", r.path)) { r.how = "the Steam Deck's own user (/home/deck)"; return r; }
        note(names.empty() ? "/home has no user folders" : "/home has several user folders and none is called deck");
    }
    return r;
}

std::vector<fs::path> mounted_libraries(const std::vector<fs::path>& parents, size_t cap) {
    std::vector<fs::path> out;
    size_t looked = 0;
    const auto is_dir = [](const fs::path& p) {
        std::error_code ec;
        return fs::is_directory(p, ec);
    };
    const auto consider = [&](const fs::path& dir) {
        if (is_dir(dir / "steamapps")) out.push_back(dir);
        else if (is_dir(dir / "SteamLibrary" / "steamapps")) out.push_back(dir / "SteamLibrary");
    };
    for (const auto& parent : parents) {
        std::error_code ec;
        const fs::directory_iterator end;
        for (fs::directory_iterator a(parent, ec); !ec && a != end && looked < cap; a.increment(ec)) {
            std::error_code ea;
            if (!a->is_directory(ea)) continue;
            ++looked;
            consider(a->path());
            std::error_code eb;
            for (fs::directory_iterator b(a->path(), eb); !eb && b != end && looked < cap; b.increment(eb)) {
                std::error_code ec2;
                if (!b->is_directory(ec2)) continue;
                ++looked;
                consider(b->path());
            }
        }
    }
    return out;
}

std::vector<std::string> explain_re8_search(const std::vector<fs::path>& roots, bool vdf_paths_are_unix) {
    std::vector<std::string> lines;
    std::error_code ec;
    for (const auto& root : roots) {
        const std::string name = root.u8string();
        if (!fs::is_directory(root, ec)) {
            lines.push_back(name + ": not there");
        } else if (!fs::is_directory(root / "steamapps", ec)) {
            lines.push_back(name + ": there, but it has no steamapps folder (not a Steam folder)");
        } else {
            const auto libs = steam_library_roots(root, vdf_paths_are_unix);
            std::string list;
            for (size_t i = 1; i < libs.size(); ++i) list += (list.empty() ? "" : ", ") + libs[i].u8string();
            lines.push_back(name + ": a Steam folder; " + (libs.size() > 1 ? "its libraries: " + list : std::string("libraryfolders.vdf lists no other library")) + "; re8.exe is in none of them");
        }
    }
    return lines;
}

// ---- who you are on Steam, and who your friends are, from Steam's own files (12.32, 2 Dec) ------------------------------------------------------------

namespace {

struct VTok {
    enum Kind { Str, Open, Close } kind;
    std::string s;
};
// Valve's KeyValues text as strings and braces (vdf_tokens in game_locator.cpp keeps only the strings, so the nesting is lost there).
std::vector<VTok> vdf_structure_tokens(const std::string& text) {
    std::vector<VTok> t;
    size_t i = 0;
    while (i < text.size()) {
        const char c = text[i];
        if (c == '"') {
            std::string tok;
            ++i;
            while (i < text.size() && text[i] != '"') {
                if (text[i] == '\\' && i + 1 < text.size()) {
                    ++i;
                    const char e = text[i];
                    tok += (e == 'n') ? '\n' : (e == 't') ? '\t' : e;
                } else {
                    tok += text[i];
                }
                ++i;
            }
            ++i;
            t.push_back({VTok::Str, tok});
        } else if (c == '{') {
            t.push_back({VTok::Open, std::string()});
            ++i;
        } else if (c == '}') {
            t.push_back({VTok::Close, std::string()});
            ++i;
        } else if (c == '/' && i + 1 < text.size() && text[i + 1] == '/') {
            while (i < text.size() && text[i] != '\n') ++i;
        } else {
            ++i;
        }
    }
    return t;
}

struct VNode {
    std::string key, value;
    bool block = false;
    std::vector<VNode> kids;
};

void vdf_read_block(const std::vector<VTok>& t, size_t& i, std::vector<VNode>& out, int depth) {
    while (i < t.size()) {
        if (t[i].kind == VTok::Close) {
            ++i;
            return;
        }
        if (t[i].kind == VTok::Open) {  // a brace with no key in front of it: skipped
            ++i;
            continue;
        }
        VNode n;
        n.key = t[i].s;
        ++i;
        if (i < t.size() && t[i].kind == VTok::Str) {
            n.value = t[i].s;
            ++i;
        } else if (i < t.size() && t[i].kind == VTok::Open) {
            ++i;
            n.block = true;
            if (depth < 20) {
                vdf_read_block(t, i, n.kids, depth + 1);
            } else {  // too deep to keep: skipped to its closing brace
                int open = 1;
                while (i < t.size() && open > 0) {
                    if (t[i].kind == VTok::Open) ++open;
                    else if (t[i].kind == VTok::Close) --open;
                    ++i;
                }
            }
        }
        out.push_back(std::move(n));
    }
}

std::vector<VNode> vdf_parse(const std::string& text) {
    const auto t = vdf_structure_tokens(text);
    size_t i = 0;
    std::vector<VNode> root;
    vdf_read_block(t, i, root, 0);
    return root;
}

const VNode* find_block(const std::vector<VNode>& nodes, const char* key) {
    const std::string want = lower_of(key);
    for (const auto& n : nodes) {
        if (n.block && lower_of(n.key) == want) return &n;
    }
    return nullptr;
}
std::string value_of(const VNode& n, const char* key) {
    const std::string want = lower_of(key);
    for (const auto& k : n.kids) {
        if (!k.block && lower_of(k.key) == want) return k.value;
    }
    return {};
}

bool all_digits(const std::string& s) {
    return !s.empty() && std::all_of(s.begin(), s.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; });
}
// A key that names an account: a SteamID64 (17 digits, 7656119...) or the 32-bit account id (the number in a userdata folder's name). 0 = it is neither.
uint64_t id64_from_key(const std::string& key) {
    if (!all_digits(key) || key.size() > 17) return 0;
    const uint64_t v = std::strtoull(key.c_str(), nullptr, 10);
    if (key.size() == 17) return key.compare(0, 7, "7656119") == 0 ? v : 0;
    return (v >= 1 && v <= 0xFFFFFFFFULL) ? steam64_from_account(static_cast<uint32_t>(v)) : 0;
}

std::string slurp_capped(const fs::path& p, size_t cap) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return {};
    std::string out(cap, '\0');
    in.read(&out[0], static_cast<std::streamsize>(cap));
    out.resize(static_cast<size_t>(in.gcount()));
    return out;
}

void sort_by_name(std::vector<SteamLocalPerson>& v) {
    std::stable_sort(v.begin(), v.end(), [](const SteamLocalPerson& a, const SteamLocalPerson& b) {
        const std::string x = lower_of(a.name), y = lower_of(b.name);
        return x != y ? x < y : a.id < b.id;
    });
}

}  // namespace

std::vector<SteamLocalPerson> parse_loginusers(const std::string& text, size_t* most_recent) {
    std::vector<SteamLocalPerson> out;
    if (most_recent) *most_recent = 0;
    const auto root = vdf_parse(text);
    const VNode* users = find_block(root, "users");
    if (!users) return out;
    bool have_recent = false;
    for (const auto& u : users->kids) {
        if (!u.block) continue;
        const uint64_t id = id64_from_key(u.key);
        if (id == 0) continue;
        SteamLocalPerson p;
        p.id = id;
        p.name = value_of(u, "PersonaName");
        if (p.name.empty()) p.name = value_of(u, "AccountName");
        if (!have_recent && value_of(u, "MostRecent") == "1") {
            have_recent = true;
            if (most_recent) *most_recent = out.size();
        }
        out.push_back(std::move(p));
    }
    return out;
}

std::vector<SteamLocalPerson> parse_localconfig_friends(const std::string& text) {
    std::vector<SteamLocalPerson> out;
    const auto root = vdf_parse(text);
    const VNode* store = find_block(root, "UserLocalConfigStore");
    const VNode* friends = store ? find_block(store->kids, "friends") : find_block(root, "friends");
    if (!friends) return out;
    for (const auto& f : friends->kids) {
        if (!f.block) continue;
        const uint64_t id = id64_from_key(f.key);
        const std::string name = value_of(f, "name");
        if (id == 0 || name.empty()) continue;  // a friend without a name is no use in a menu
        SteamLocalPerson p;
        p.id = id;
        p.name = name;
        out.push_back(std::move(p));
    }
    sort_by_name(out);
    return out;
}

SteamLocalPeople read_steam_local_people(const fs::path& root) {
    SteamLocalPeople r;
    std::error_code ec;
    r.found_steam = fs::is_directory(root / "config", ec) || fs::is_directory(root / "userdata", ec);
    if (!r.found_steam) return r;
    constexpr size_t kMaxFile = 16u * 1024u * 1024u;
    size_t recent = 0;
    r.accounts = parse_loginusers(slurp_capped(root / "config" / "loginusers.vdf", kMaxFile), &recent);
    if (!r.accounts.empty()) {
        if (recent > 0 && recent < r.accounts.size()) std::rotate(r.accounts.begin(), r.accounts.begin() + static_cast<std::ptrdiff_t>(recent), r.accounts.begin() + static_cast<std::ptrdiff_t>(recent) + 1);
        r.me = r.accounts.front();
    } else {
        r.note = "Steam's config/loginusers.vdf was not found or lists nobody, so your own SteamID64 is not known from the files.";
    }
    // the friends of the account that signed in last; with no such account, the friends file with the most names in userdata
    std::vector<fs::path> files;
    if (r.me.id != 0) {
        files.push_back(root / "userdata" / std::to_string(account_from_steam64(r.me.id)) / "config" / "localconfig.vdf");
    } else {
        for (fs::directory_iterator it(root / "userdata", ec), end; !ec && it != end; it.increment(ec)) {
            std::error_code e2;
            if (it->is_directory(e2) && all_digits(it->path().filename().string())) files.push_back(it->path() / "config" / "localconfig.vdf");
        }
    }
    for (const auto& f : files) {
        auto list = parse_localconfig_friends(slurp_capped(f, kMaxFile));
        if (list.size() > r.friends.size()) r.friends = std::move(list);
    }
    r.friends.erase(std::remove_if(r.friends.begin(), r.friends.end(), [&](const SteamLocalPerson& p) { return p.id == r.me.id; }), r.friends.end());
    if (r.friends.empty() && r.note.empty()) r.note = "Steam's files list no friends for this account (userdata/<id>/config/localconfig.vdf has none, or Steam has not written it yet).";
    return r;
}

std::string describe_person(const SteamLocalPerson& p) {
    return p.name.empty() ? std::to_string(p.id) : p.name + " (" + std::to_string(p.id) + ")";
}

std::string describe_asset(const ReleaseAsset& a) {
    char buf[64];
    if (a.size == 0) return a.name;
    if (a.size < 1024 * 1024) std::snprintf(buf, sizeof(buf), " (%llu KB)", static_cast<unsigned long long>((a.size + 1023) / 1024));
    else std::snprintf(buf, sizeof(buf), " (%.1f MB)", static_cast<double>(a.size) / (1024.0 * 1024.0));
    return a.name + buf;
}

}  // namespace re7mp
