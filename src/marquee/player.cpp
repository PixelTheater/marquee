#include "marquee/player.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include "marquee/transition.h"

namespace marquee {

namespace {
constexpr uint32_t kForever = std::numeric_limits<uint32_t>::max();
constexpr uint32_t kMinPageMs = 1500;
constexpr uint32_t kFitHoldMs = 1000;
constexpr uint32_t kDefaultAnimationMs = 5000;
}  // namespace

// ---- ScrollPlan ----

ScrollPlan::ScrollPlan(const Strip& strip, const Section& s, const Geometry& g) {
  bool roll = s.mode == Mode::roll;
  pitch_ = roll ? g.pitch_y() : g.pitch_x();
  step_ = s.mode == Mode::step;
  // The display's length along the travel, with one trailing gap, so `fit` ends with the last line or
  // character flush with the far edge.
  float span = static_cast<float>(roll ? g.rows * g.pitch_y() : g.cols * g.pitch_x());
  float cps = std::max(s.cps, 0.1f);
  // A scroll passes cps characters a second; a roll passes cps / cols lines a second, so it reads at about the
  // same speed when the lines are full.
  speed_ = (roll ? cps / std::max<int>(g.cols, 1) : cps) * pitch_ / 1000.0f;
  if (s.range == Range::fit) {
    start_ = 0;
    end_ = std::max(0.0f, strip.length - span);
    hold_start_ = hold_end_ = s.hold_ms ? s.hold_ms : kFitHoldMs;
  } else {
    start_ = -span;
    end_ = static_cast<float>(strip.length);
  }
  // A pause stops the scroll once the text before it is fully on the display.
  for (const Strip::Pause& p : strip.pauses) stops_.push_back({std::clamp(p.at - span, start_, end_), p.ms});
  // A roll with a hold stops each time the lines line up with the display's lines.
  if (roll && s.hold_ms) {
    for (int at = static_cast<int>(start_) + pitch_; at < end_; at += pitch_) {
      stops_.push_back({static_cast<float>(at), s.hold_ms});
    }
    std::stable_sort(stops_.begin(), stops_.end(), [](const Stop& a, const Stop& b) { return a.at < b.at; });
  }
  float travel = (end_ - start_) / speed_;
  uint32_t stops = 0;
  for (const Stop& st : stops_) stops += st.ms;
  duration_ = hold_start_ + static_cast<uint32_t>(std::lround(travel)) + stops + hold_end_;
}

float ScrollPlan::offset(uint32_t ms) const {
  if (ms < hold_start_) return start_;
  float t = static_cast<float>(ms - hold_start_);
  float pos = start_;
  float result = end_;
  bool found = false;
  for (const Stop& st : stops_) {
    float travel = (st.at - pos) / speed_;
    if (t < travel) {
      result = pos + t * speed_;
      found = true;
      break;
    }
    t -= travel;
    pos = st.at;
    if (t < st.ms) {
      result = pos;
      found = true;
      break;
    }
    t -= st.ms;
  }
  if (!found) result = std::min(end_, pos + t * speed_);
  if (step_) result = start_ + std::floor((result - start_) / pitch_) * pitch_;
  return result;
}

// ---- Player ----

Player::Player(const Geometry& g, const Font* font)
    : g_(g), tiling_(Tiling::grid(g, g.cols, g.rows)), fonts_(font) {
  from_.resize(g);
  to_.resize(g);
  last_.resize(g);
}

bool Player::set_tiling(const Tiling& t) {
  if (t.geometry() != g_ || !t.valid()) return false;
  tiling_ = t;
  return true;
}

void Player::play(std::string_view text, uint32_t now) { play(markup_.parse(text, defaults_), now); }

void Player::play(Message m, uint32_t now) {
  msg_ = std::move(m);
  refs_.resize(msg_.elements.size());
  for (size_t k = 0; k < msg_.elements.size(); ++k) {
    const Element& e = msg_.elements[k];
    refs_[k] = e.kind == Element::Kind::glyph ? fonts_.resolve(e.value, msg_.styles[e.style].font) : GlyphRef();
  }
  done_ = false;
  sec_ = 0;
  anim_.reset();
  if (msg_.sections.empty()) {
    done_ = true;
    phase_ = Phase::idle;
    return;
  }
  begin_section(now);
}

void Player::skip(uint32_t now) {
  if (done_ || sec_ < 0) return;
  end_section(now);
}

void Player::begin_section(uint32_t at) {
  const Section& s = msg_.sections[sec_];
  anim_.reset();
  if (s.animation >= 0) {
    const AnimationInfo& info = animation_info(s.animation);
    anim_ = info.make();
    anim_->tiles(tiling_);
    anim_->begin(g_, seed_ + static_cast<uint32_t>(sec_) * 7919u);
    run_len_ = s.animation_ms ? s.animation_ms : anim_->natural_ms();
    if (!run_len_) run_len_ = info.ms ? info.ms : kDefaultAnimationMs;
    pages_.clear();
    enter(at, Phase::run);
  } else if (s.mode == Mode::pages) {
    pages_ = paginate(msg_, s, g_);
    page_ = 0;
    if (pages_.empty()) {
      end_section(at);
      return;
    }
    begin_page(at);
  } else {
    pages_.clear();
    strip_ = s.mode == Mode::roll ? make_roll(msg_, s, g_) : make_strip(msg_, s, g_);
    plan_ = ScrollPlan(strip_, s, g_);
    run_len_ = plan_.duration();
    enter(at, Phase::run);
  }
}

void Player::begin_page(uint32_t at) { enter(at, Phase::hold); }

// Starts the section's transition into the next screen; with no transition, goes straight to `next`.
void Player::enter(uint32_t at, Phase next) {
  const Section& s = msg_.sections[sec_];
  after_enter_ = next;
  content_start_ = at;
  from_.draw(last_);
  draw_content(at, 0, to_);
  tr_ = s.transition;
  uint32_t ms = transition_ms(tr_, to_, s.transition_ms);
  phase_start_ = at;
  if (ms == 0) {
    phase_ = next;
  } else {
    phase_ = Phase::enter;
    phase_len_ = ms;
    return;
  }
  // No transition: the content phase starts now.
  phase_len_ = next == Phase::hold ? page_hold(pages_[page_], s) : run_len_;
}

uint32_t Player::page_hold(const Page& p, const Section& s) const {
  uint32_t ms = s.hold_ms;
  if (!ms) ms = std::max(kMinPageMs, static_cast<uint32_t>(p.chars * 1000.0f / std::max(s.cps, 0.1f)));
  return ms + p.pause_ms;
}

void Player::finish_phase(uint32_t at) {
  const Section& s = msg_.sections[sec_];
  switch (phase_) {
    case Phase::enter: {
      phase_ = after_enter_;
      phase_start_ = at;
      content_start_ = at;
      phase_len_ = phase_ == Phase::hold ? page_hold(pages_[page_], s) : run_len_;
      break;
    }
    case Phase::hold:
      if (page_ + 1 < static_cast<int>(pages_.size())) {
        ++page_;
        begin_page(at);
      } else {
        end_section(at);
      }
      break;
    case Phase::run:
      end_section(at);
      break;
    case Phase::idle:
      break;
  }
}

void Player::end_section(uint32_t at) {
  if (sec_ + 1 < static_cast<int>(msg_.sections.size())) {
    ++sec_;
    begin_section(at);
  } else {
    done_ = true;
    phase_len_ = kForever;  // the last screen stays up
  }
}

void Player::draw_content(uint32_t now, uint32_t rel, Canvas& out) {
  out.clear();
  if (anim_) {
    anim_->render(rel, out);
    uint8_t lv = msg_.sections[sec_].animation_level;
    if (lv < level::bright) out.fade(lv);
  } else if (!pages_.empty()) {
    draw_placed(out, pages_[page_].glyphs, 0, 0, context(now));
  } else {
    int off = static_cast<int>(std::floor(plan_.offset(rel)));
    bool roll = msg_.sections[sec_].mode == Mode::roll;
    draw_placed(out, strip_.glyphs, roll ? 0 : -off, roll ? -off : 0, context(now));
  }
}

void Player::update(uint32_t now, Canvas& out) {
  if (out.width() != g_.width() || out.height() != g_.height()) out.resize(g_);
  if (sec_ < 0 || phase_ == Phase::idle) {
    out.draw(last_);
    return;
  }
  // Catch up on phases that ended since the last call (several, if calls are far apart).
  int guard = 0;
  while (!done_ && phase_len_ != kForever && now - phase_start_ >= phase_len_ && guard++ < 1000) {
    finish_phase(phase_start_ + phase_len_);
  }
  uint32_t rel = now - content_start_;
  if (phase_ == Phase::enter) {
    draw_content(now, 0, to_);
    float t = std::min(1.0f, static_cast<float>(now - phase_start_) / static_cast<float>(phase_len_));
    out.clear();
    transition_info(tr_).fn({from_, to_, out, t, phase_len_, *fonts_.base(), seed_ + static_cast<uint32_t>(page_)});
  } else {
    draw_content(now, rel, out);
  }
  last_.draw(out);
}

}  // namespace marquee
