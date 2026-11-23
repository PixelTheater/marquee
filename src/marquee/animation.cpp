#include "marquee/animation.h"

#include <vector>

namespace marquee {

namespace animations {
std::unique_ptr<Animation> make_meteor();
std::unique_ptr<Animation> make_space();
std::unique_ptr<Animation> make_test_cols();
std::unique_ptr<Animation> make_test_rows();
std::unique_ptr<Animation> make_test_cells();
std::unique_ptr<Animation> make_test_fill();
std::unique_ptr<Animation> make_test_levels();
std::unique_ptr<Animation> make_test_tiles();
std::unique_ptr<Animation> make_test_gaps();
}  // namespace animations

namespace {
std::vector<AnimationInfo>& registry() {
  static std::vector<AnimationInfo> list = {
      {"meteor", animations::make_meteor, 10000},
      {"space", animations::make_space, 15000},
      {"test-cols", animations::make_test_cols, 0},
      {"test-rows", animations::make_test_rows, 0},
      {"test-cells", animations::make_test_cells, 0},
      {"test-fill", animations::make_test_fill, 3000},
      {"test-levels", animations::make_test_levels, 3000},
      {"test-tiles", animations::make_test_tiles, 0},
      {"test-gaps", animations::make_test_gaps, 0},
  };
  return list;
}
}  // namespace

int find_animation(std::string_view name) {
  auto& list = registry();
  for (size_t i = 0; i < list.size(); ++i) {
    if (name == list[i].name) return static_cast<int>(i);
  }
  return -1;
}

const AnimationInfo& animation_info(int index) {
  auto& list = registry();
  return list[index >= 0 && index < static_cast<int>(list.size()) ? index : 0];
}

int animation_count() { return static_cast<int>(registry().size()); }

int add_animation(const AnimationInfo& info) {
  registry().push_back(info);
  return static_cast<int>(registry().size() - 1);
}

}  // namespace marquee
