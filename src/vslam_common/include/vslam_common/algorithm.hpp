#ifndef VSLAM_COMMON__ALGORITHM_HPP_
#define VSLAM_COMMON__ALGORITHM_HPP_

#include <string>
#include <vector>

namespace vslam_common
{

struct AlgorithmBackend
{
  std::string algorithm;
  std::string backend;
};

bool is_supported(
  const std::string & algorithm,
  const std::string & backend,
  const std::vector<AlgorithmBackend> & supported);

std::string format_supported(const std::vector<AlgorithmBackend> & supported);

std::string make_unsupported_error(
  const std::string & stage,
  const std::string & algorithm,
  const std::string & backend,
  const std::vector<AlgorithmBackend> & supported);

void throw_if_unsupported(
  const std::string & stage,
  const std::string & algorithm,
  const std::string & backend,
  const std::vector<AlgorithmBackend> & supported);

}  // namespace vslam_common

#endif  // VSLAM_COMMON__ALGORITHM_HPP_
