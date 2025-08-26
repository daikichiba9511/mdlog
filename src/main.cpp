#include "mdlog/version.hpp"
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

int cmd_new(const std::vector<std::string> &);
int cmd_carry(const std::vector<std::string> &);
int cmd_stats(const std::vector<std::string> &);

static void print_help() {
  std::cout << "mdlog " << mdlog_version()
            << "\n"
               "Usage:\n"
               "  mdlog new [--template <path to template>]\n"
               "  mdlog carry\n"
               "  mdlog stats [--month YYYY-MM]\n"
               "  mdlog --version\n"
               "  mdlog --help\n";
}

int main(int argc, char **argv) {
  std::vector<std::string> args(argv + 1, argv + argc);
  if (args.empty() || args[0] == "--help" || args[0] == "-h") {
    print_help();
    return 0;
  }

  if (args[0] == "--version") {
    std::cout << mdlog_version() << "\n";
    return 0;
  }

  auto sub = args[0];
  std::vector<std::string> subargs(args.begin() + 1, args.end());
  if (sub == "new")
    return cmd_new(subargs);
  if (sub == "carry")
    return cmd_carry(subargs);
  if (sub == "stats")
    return cmd_stats(subargs);
  std::cerr << "Unknown Command: " << sub << "\n";
  print_help();
  return 1;
}
