#include <chrono>
#include <cstring>
#include <expected>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <spdlog/spdlog.h>
#include <string>
#include <string_view>
#include <vector>

namespace fs = std::filesystem;

/**
 * @brief get allowed template directories
 * @return array of allowed directories
 */
std::vector<fs::path> get_allowed_template_dirs() {
  std::vector<fs::path> dirs;
  // 現在のディレクトリ配下
  dirs.push_back(fs::current_path() / ".mdlog");

  // HOMEディレクトリを安全に追加
  if (const char *home = std::getenv("HOME")) {
    // HOMEの妥当性チェック
    if (std::strlen(home) > 0 && std::strlen(home) < 4096) {
      try {
        fs::path home_path(home);
        if (fs::exists(home_path) && fs::is_directory(home_path)) {
          auto canonical_home = fs::canonical(home_path);
          dirs.push_back(canonical_home / ".config" / "mdlog");
        }
      } catch (const fs::filesystem_error &) {
      }
    }
  }
  return dirs;
}

/**
 * @brief get allowed template directories (cached)
 * @return array of allowed directories
 */
const std::vector<fs::path> &get_allowed_dirs() noexcept {
  const static auto dirs = get_allowed_template_dirs();
  return dirs;
}

/**
 * @brief check if the path is safe (under allowed directories)
 * @return true if the path is safe
 */
bool is_path_safe(const fs::path &path) {
  try {
    auto canonical = fs::weakly_canonical(path);
    const auto &allowed_dirs = get_allowed_dirs();
    spdlog::debug("Checking if path '{}' is safe", canonical.string());
    for (const auto &allowed : allowed_dirs) {
      auto allowed_canonical = fs::weakly_canonical(allowed);
      spdlog::debug("Comparing against allowed directory: {}",
                    allowed_canonical.string());
      if (canonical.string().starts_with(allowed_canonical.string())) {
        spdlog::debug("Path '{}' is safe (under {})", canonical.string(),
                      allowed_canonical.string());
        return true;
      }
    }
  } catch (const fs::filesystem_error &e) {
    spdlog::debug("Filesystem error while checking path safety: {}", e.what());
    return false;
  }
  spdlog::debug("Path '{}' is not under any allowed directory", path.string());
  return false;
}

/**
 * @brief read file content
 * @param p path to file
 * @return file content or error message
 */
std::expected<std::string, std::string> read_file(const fs::path &p) {
  spdlog::debug("Attempting to read file: {}", p.string());
  std::ifstream ifs(p);
  if (!ifs) {
    auto err_msg = std::format("Cannot open file: {}", p.string());
    spdlog::debug("{}", err_msg);
    return std::unexpected(err_msg);
  }
  std::string s((std::istreambuf_iterator<char>(ifs)), {});
  spdlog::debug("Successfully read {} bytes from {}", s.size(), p.string());
  return s;
}

/**
 * @brief load template file
 * @param cli_path optional path from command line
 * @return template content or error message
 */
std::expected<std::string, std::string>
load_template(std::optional<fs::path> cli_path) {
  spdlog::debug("Loading template, CLI path: {}",
                cli_path ? cli_path->string() : "(none)");

  if (cli_path) {
    if (!is_path_safe(*cli_path)) {
      auto err_msg =
          std::format("Unsafe template path: {}", cli_path->string());
      spdlog::error("{}", err_msg);
      return std::unexpected(err_msg);
    }
    if (auto s = read_file(*cli_path))
      return *s;
    auto err_msg = std::format("Template not found: {}", cli_path->string());
    spdlog::error("{}", err_msg);
    return std::unexpected(err_msg);
  }

  // 1) ./.mdlog/template.md
  auto local_template = fs::current_path() / ".mdlog" / "template.md";
  spdlog::debug("Trying local template: {}", local_template.string());
  if (auto s = read_file(local_template))
    return *s;

  // 2) $HOME/.config/mdlog/template.md
  if (const char *home = std::getenv("HOME")) {
    auto home_template = fs::path(home) / ".config" / "mdlog" / "template.md";
    spdlog::debug("Trying home template: {}", home_template.string());
    if (auto s = read_file(home_template))
      return *s;
  }

  auto err_msg = "No template found in default locations";
  spdlog::error("{}", err_msg);
  return std::unexpected(err_msg);
}

/**
 * @brief write text to file, with overwrite confirmation
 * @param p path to file
 * @param s content to write
 * @return true if successful
 */
static bool write_text(const fs::path &p, std::string_view s) {
  if (fs::exists(p)) {
    std::cout << "File " << p << " already exists. Overwrite? [y/N]: ";
    std::string ans;
    if (!std::getline(std::cin, ans))
      return false;
    if (!(ans == "y" || ans == "Y" || ans == "yes" || ans == "YES")) {
      spdlog::info("Skipped writing to {}", p.string());
      return false;
    }
  }

  std::ofstream ofs(p, std::ios::trunc); // overwrite by trunc
  if (!ofs) {
    spdlog::error("Failed to open file for writing: {}", p.string());
    return false;
  }
  ofs << s;
  spdlog::debug("Successfully wrote {} bytes to {}", s.size(), p.string());
  return true;
}

/**
 * @brief calculate the week of the month for a given date
 * @param ymd year_month_day object
 * @return week of the month (1-based)
 */
int week_of_month(std::chrono::year_month_day ymd) noexcept {
  int day = unsigned(ymd.day());
  return (day - 1) / 7 + 1;
}

/**
 * @brief create a new weekly log file
 * @param args command line arguments
 * @return exit code (0 for success, 1 for error)
 */
int cmd_new(const std::vector<std::string> &args) {
  using namespace std::chrono;

  spdlog::debug("cmd_new called with {} arguments", args.size());

  // 引数解析
  std::optional<std::filesystem::path> tpl_arg;
  for (size_t i = 0; i < args.size(); ++i) {
    if (args[i] == "--template" && i + 1 < args.size()) {
      auto tpl_path = std::filesystem::path(args[i + 1]);
      if (!is_path_safe(tpl_path)) {
        spdlog::error("Unsafe template path: {}", tpl_path.string());
        return 1;
      }
      tpl_arg = tpl_path;
      spdlog::debug("Template path set to: {}", tpl_path.string());
      ++i;
    } else {
      spdlog::error("Unknown option: {}", args[i]);
      return 1;
    }
  }

  auto today = year_month_day{floor<days>(system_clock::now())};
  int year = int(today.year());
  unsigned month = unsigned(today.month());

  fs::path root = fs::current_path() / "logs" / std::format("{}", year);
  spdlog::debug("Creating directory: {}", root.string());
  fs::create_directories(root);

  auto week_of_today = week_of_month(today);
  fs::path out = root / std::format("{}-{}-W{}.md", year, month, week_of_today);
  spdlog::debug("Output file will be: {}", out.string());

  // 簡易テンプレ適用
  auto tpl_or_err = load_template(tpl_arg);
  if (!tpl_or_err) {
    spdlog::error("Template load failed: {}", tpl_or_err.error());
    return 1;
  }
  auto body = *tpl_or_err;
  spdlog::debug("Template loaded successfully, size: {} bytes", body.size());

  // ちゃんと置換するなら {${KEY}} を探すミニ関数を用意する
  // ここでは省略（まずは雰囲気の雛形）
  if (!write_text(out, body)) {
    spdlog::error("Failed to write file: {}", out.string());
    return 1;
  }
  spdlog::info("Created new log file: {}", out.string());
  return 0;
}
