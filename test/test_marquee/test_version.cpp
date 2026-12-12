// The version in version.h, against library.json, which PlatformIO reads.

#include <doctest.h>

#include <fstream>
#include <sstream>
#include <string>

#include "marquee.h"

TEST_CASE("version: the numbers make the string") {
  const std::string parts = std::to_string(MARQUEE_VERSION_MAJOR) + "." + std::to_string(MARQUEE_VERSION_MINOR) +
                            "." + std::to_string(MARQUEE_VERSION_PATCH);
  CHECK(parts == MARQUEE_VERSION);
}

TEST_CASE("version: library.json has the same version") {
  std::ifstream in("library.json");  // pio test runs from the project folder
  REQUIRE(in.good());
  std::stringstream json;
  json << in.rdbuf();
  CHECK(json.str().find("\"version\": \"" MARQUEE_VERSION "\"") != std::string::npos);
}
