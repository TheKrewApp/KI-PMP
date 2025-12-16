#ifndef TILDA_HPP
#define TILDA_HPP

#include <string>

inline std::string expandTilde(const std::string &path) {
  if (!path.empty() && path[0] == '~') {
    const char *home = std::getenv("HOME");
    if (home) {
      return std::string(home) + path.substr(1);
    }
  }
  return path;
}

#endif // !TILDA_HPP
