#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
  const std::string_view command = argc > 1 ? argv[1] : "--help";
  if (command == "--version") {
    std::cout << "tileforge " << TILEFORGE_VERSION << '\n';
    return 0;
  }
  if (command == "--help") {
    std::cout << "usage: tileforge [--help | --version]\n";
    return 0;
  }
  std::cerr << "tileforge: unknown command '" << command << "'\n";
  return 2;
}
