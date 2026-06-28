#ifndef VSLAM_COMMON__PARAMETER_UTILS_HPP_
#define VSLAM_COMMON__PARAMETER_UTILS_HPP_

#include <cstdint>
#include <string>
#include <vector>

#include "rclcpp/rclcpp.hpp"

#include "vslam_common/algorithm.hpp"

namespace vslam_common
{

std::string normalize_token(const std::string & value);

std::string declare_string_parameter(
  rclcpp::Node & node,
  const std::string & name,
  const std::string & default_value);

bool declare_bool_parameter(
  rclcpp::Node & node,
  const std::string & name,
  bool default_value);

int declare_int_parameter(
  rclcpp::Node & node,
  const std::string & name,
  int default_value);

double declare_double_parameter(
  rclcpp::Node & node,
  const std::string & name,
  double default_value);

void require_non_empty(
  const std::string & parameter_name,
  const std::string & value);

void require_positive(
  const std::string & parameter_name,
  double value);

void require_non_negative(
  const std::string & parameter_name,
  int64_t value);

AlgorithmBackend declare_algorithm_backend(
  rclcpp::Node & node,
  const std::string & default_algorithm,
  const std::string & default_backend,
  const std::vector<AlgorithmBackend> & supported,
  const std::string & stage);

}  // namespace vslam_common

#endif  // VSLAM_COMMON__PARAMETER_UTILS_HPP_
