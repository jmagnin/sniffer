// SPDX-License-Identifier: MIT
// YotasaweSniffer core: channel selection from the 2-position slide switch.
#pragma once
#include <cstdint>

namespace sniffer {

enum class Channel : std::uint8_t { Unknown, Real, Exercise };

constexpr std::uint32_t kRealKhz = 121500;      // real ELT
constexpr std::uint32_t kExerciseKhz = 121375;  // exercise beacons (owner-confirmed)

constexpr std::uint32_t channel_khz(Channel c) {
  return c == Channel::Real ? kRealKhz : c == Channel::Exercise ? kExerciseKhz : 0;
}

// Raw switch reading: the two contacts of an SPDT slide switch, EACH wired to its
// own input (do not derive one from the other: a disconnected wire would then look
// like a valid position instead of Unknown). Exactly one should be closed. Both
// or neither means a bounce or a fault.
struct SwitchReading {
  bool real_closed;
  bool exercise_closed;
};

// Debounces the switch. The switch position IS the state: nothing is stored, so
// the channel can never disagree with the physical switch after a battery swap.
// While the reading is invalid or still settling, channel() is Unknown and
// muted() is true so the UI can show "CANAL ?" and keep the audio off.
class ChannelSelector {
 public:
  explicit ChannelSelector(std::uint32_t settle_ms = 30) : settle_ms_(settle_ms) {}

  // Returns true when the committed channel changed on this call, INCLUDING the
  // change to Unknown. Any departure from a committed position mutes at once
  // (Unknown) and the new position must then be stable for settle_ms before it is
  // committed, so a bouncing switch can never leave the old channel audible.
  // On a true return the caller must retune/mute, reset filters, peak and
  // auto-range, and (once a channel is committed) play the channel cue.
  bool update(SwitchReading r, std::uint32_t now_ms) {
    Channel seen = Channel::Unknown;
    if (r.real_closed && !r.exercise_closed) seen = Channel::Real;
    else if (r.exercise_closed && !r.real_closed) seen = Channel::Exercise;

    if (seen != candidate_) {
      candidate_ = seen;
      since_ms_ = now_ms;
      if (committed_ != Channel::Unknown) {
        committed_ = Channel::Unknown;
        return true;
      }
      return false;
    }
    if (candidate_ != committed_ && now_ms - since_ms_ >= settle_ms_) {
      committed_ = candidate_;
      return true;
    }
    return false;
  }

  Channel channel() const { return committed_; }
  bool muted() const { return committed_ == Channel::Unknown; }

 private:
  std::uint32_t settle_ms_;
  Channel committed_ = Channel::Unknown;
  Channel candidate_ = Channel::Unknown;
  std::uint32_t since_ms_ = 0;
};

}  // namespace sniffer
