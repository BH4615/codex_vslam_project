#include "vslam_common/parameter_utils.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <sstream>
#include <stdexcept>

namespace vslam_common
{
namespace
{

std::string trim(const std::string & value)
{
  const auto begin = std::find_if_not(
    value.begin(), value.end(),
    [](unsigned char c) { return std::isspace(c) != 0; });
  const auto end = std::find_if_not(
    value.rbegin(), value.rend(),
    [](unsigned char c) { return std::isspace(c) != 0; }).base();

  if (begin >= end) {
    return "";
  }
  return std::string(begin, end);
}

}  // namespace

std::string normalize_token(const std::string & value)
{
  std::string normalized = trim(value);
  std::transform(
    normalized.begin(), normalized.end(), normalized.begin(),
    [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return normalized;
}

bool is_supported(
  const std::string & algorithm,
  const std::string & backend,
  const std::vector<AlgorithmBackend> & supported)
{
  const auto normalized_algorithm = normalize_token(algorithm);
  const auto normalized_backend = normalize_token(backend);

  return std::any_of(
    supported.begin(), supported.end(),
    [&](const AlgorithmBackend & item) {
      return normalize_token(item.algorithm) == normalized_algorithm &&
             normalize_token(item.backend) == normalized_backend;
    });
}

std::string format_supported(const std::vector<AlgorithmBackend> & supported)
{
  if (supported.empty()) {
    return "none";
  }

  std::ostringstream stream;
  for (std::size_t i = 0; i < supported.size(); ++i) {
    if (i > 0) {
      stream << ", ";
    }
    stream << supported[i].algorithm << "/" << supported[i].backend;
  }
  return stream.str();
}

std::string make_unsupported_error(
  const std::string & stage,
  const std::string & algorithm,
  const std::string & backend,
  const std::vector<AlgorithmBackend> & supported)
{
  std::ostringstream stream;
  stream << "Unsupported " << stage << " algorithm/backend: "
         << algorithm << "/" << backend
         << ". Supported: " << format_supported(supported);
  return stream.str();
}

void throw_if_unsupported(
  const std::string & stage,
  const std::string & algorithm,
  const std::string & backend,
  const std::vector<AlgorithmBackend> & supported)
{
  if (!is_supported(algorithm, backend, supported)) {
    throw std::invalid_argument(make_unsupported_error(stage, algorithm, backend, supported));
  }
}

std::string declare_string_parameter(
  rclcpp::Node & node,
  const std::string & name,
  const std::string & default_value)
{
  return node.declare_parameter<std::string>(name, default_value);
}

bool declare_bool_parameter(
  rclcpp::Node & node,
  const std::string & name,
  bool default_value)
{
  return node.declare_parameter<bool>(name, default_value);
}

int declare_int_parameter(
  rclcpp::Node & node,
  const std::string & name,
  int default_value)
{
  return node.declare_parameter<int>(name, default_value);
}

double declare_double_parameter(
  rclcpp::Node & node,
  const std::string & name,
  double default_value)
{
  return node.declare_parameter<double>(name, default_value);
}

void require_non_empty(
  const std::string & parameter_name,
  const std::string & value)
{
  if (trim(value).empty()) {
    throw std::invalid_argument("Parameter '" + parameter_name + "' must not be empty");
  }
}

void require_positive(
  const std::string & parameter_name,
  double value)
{
  if (!std::isfinite(value) || value <= 0.0) {
    throw std::invalid_argument("Parameter '" + parameter_name + "' must be positive");
  }
}

void require_non_negative(
  const std::string & parameter_name,
  int64_t value)
{
  if (value < 0) {
    throw std::invalid_argument("Parameter '" + parameter_name + "' must be non-negative");
  }
}

AlgorithmBackend declare_algorithm_backend(
  rclcpp::Node & node,
  const std::string & default_algorithm,
  const std::string & default_backend,
  const std::vector<AlgorithmBackend> & supported,
  const std::string & stage)
{
  AlgorithmBackend selected{
    normalize_token(declare_string_parameter(node, "algorithm", default_algorithm)),
    normalize_token(declare_string_parameter(node, "backend", default_backend))
  };

  require_non_empty("algorithm", selected.algorithm);
  require_non_empty("backend", selected.backend);
  throw_if_unsupported(stage, selected.algorithm, selected.backend, supported);
  return selected;
}

}  // namespace vslam_common
