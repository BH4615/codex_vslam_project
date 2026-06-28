#ifndef VSLAM_COMMON__STOPWATCH_HPP_
#define VSLAM_COMMON__STOPWATCH_HPP_

#include <chrono>

namespace vslam_common
{

class Stopwatch
{
public:
  using Clock = std::chrono::steady_clock;

  Stopwatch()
  : start_time_(Clock::now())
  {
  }

  void reset()
  {
    start_time_ = Clock::now();
  }

  double elapsed_ms() const
  {
    const auto elapsed = Clock::now() - start_time_;
    return std::chrono::duration<double, std::milli>(elapsed).count();
  }

private:
  Clock::time_point start_time_;
};

}  // namespace vslam_common

#endif  // VSLAM_COMMON__STOPWATCH_HPP_
