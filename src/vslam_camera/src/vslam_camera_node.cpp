#include <algorithm>
#include <chrono>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "opencv2/imgcodecs.hpp"
#include "opencv2/videoio.hpp"

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/image_encodings.hpp"
#include "sensor_msgs/msg/camera_info.hpp"
#include "sensor_msgs/msg/image.hpp"

#include "vslam_common/constants.hpp"
#include "vslam_common/parameter_utils.hpp"

namespace vslam_camera
{
namespace
{

bool has_supported_image_extension(const std::filesystem::path & path)
{
  const auto extension = vslam_common::normalize_token(path.extension().string());
  return extension == ".bmp" ||
         extension == ".jpeg" ||
         extension == ".jpg" ||
         extension == ".pgm" ||
         extension == ".png" ||
         extension == ".ppm" ||
         extension == ".tif" ||
         extension == ".tiff";
}

std::vector<std::string> collect_image_paths(const std::string & source_uri)
{
  const std::filesystem::path source_path(source_uri);
  std::vector<std::string> image_paths;

  if (std::filesystem::is_regular_file(source_path)) {
    if (has_supported_image_extension(source_path)) {
      image_paths.push_back(source_path.string());
    }
    return image_paths;
  }

  if (!std::filesystem::is_directory(source_path)) {
    return image_paths;
  }

  for (const auto & entry : std::filesystem::directory_iterator(source_path)) {
    if (entry.is_regular_file() && has_supported_image_extension(entry.path())) {
      image_paths.push_back(entry.path().string());
    }
  }

  std::sort(image_paths.begin(), image_paths.end());
  return image_paths;
}

std::string encoding_for(const cv::Mat & image)
{
  if (image.type() == CV_8UC1) {
    return sensor_msgs::image_encodings::MONO8;
  }
  if (image.type() == CV_8UC3) {
    return sensor_msgs::image_encodings::BGR8;
  }
  if (image.type() == CV_8UC4) {
    return sensor_msgs::image_encodings::BGRA8;
  }

  throw std::runtime_error("Unsupported image type. Expected 8-bit 1, 3, or 4 channel image.");
}

sensor_msgs::msg::Image make_image_message(
  const cv::Mat & image,
  const std_msgs::msg::Header & header)
{
  const auto encoding = encoding_for(image);
  sensor_msgs::msg::Image message;
  message.header = header;
  message.height = static_cast<uint32_t>(image.rows);
  message.width = static_cast<uint32_t>(image.cols);
  message.encoding = encoding;
  message.is_bigendian = false;
  message.step = static_cast<uint32_t>(image.cols * image.elemSize());
  message.data.resize(static_cast<std::size_t>(message.step) * message.height);

  if (image.isContinuous()) {
    std::copy(image.datastart, image.dataend, message.data.begin());
  } else {
    for (int row = 0; row < image.rows; ++row) {
      const auto * row_begin = image.ptr<uint8_t>(row);
      const auto * row_end = row_begin + message.step;
      std::copy(
        row_begin,
        row_end,
        message.data.begin() + static_cast<std::ptrdiff_t>(row * message.step));
    }
  }

  return message;
}

sensor_msgs::msg::CameraInfo make_camera_info_message(
  const cv::Mat & image,
  const std_msgs::msg::Header & header)
{
  sensor_msgs::msg::CameraInfo message;
  message.header = header;
  message.height = static_cast<uint32_t>(image.rows);
  message.width = static_cast<uint32_t>(image.cols);
  message.distortion_model = "plumb_bob";
  message.d = {0.0, 0.0, 0.0, 0.0, 0.0};

  const auto cx = static_cast<double>(image.cols) * 0.5;
  const auto cy = static_cast<double>(image.rows) * 0.5;
  message.k = {1.0, 0.0, cx, 0.0, 1.0, cy, 0.0, 0.0, 1.0};
  message.r = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
  message.p = {1.0, 0.0, cx, 0.0, 0.0, 1.0, cy, 0.0, 0.0, 0.0, 1.0, 0.0};
  return message;
}

}  // namespace

class CameraSourceNode : public rclcpp::Node
{
public:
  CameraSourceNode()
  : Node("vslam_camera_node")
  {
    source_type_ = vslam_common::normalize_token(
      vslam_common::declare_string_parameter(*this, "source_type", "image_sequence"));
    source_uri_ = vslam_common::declare_string_parameter(*this, "source_uri", "");
    frame_id_ = vslam_common::declare_string_parameter(
      *this, "frame_id", vslam_common::frames::kCamera);
    publish_rate_hz_ = vslam_common::declare_double_parameter(*this, "publish_rate_hz", 30.0);

    vslam_common::require_non_empty("source_type", source_type_);
    vslam_common::require_non_empty("source_uri", source_uri_);
    vslam_common::require_non_empty("frame_id", frame_id_);
    vslam_common::require_positive("publish_rate_hz", publish_rate_hz_);

    image_publisher_ = create_publisher<sensor_msgs::msg::Image>(
      vslam_common::topics::kCameraImage, rclcpp::SensorDataQoS());
    camera_info_publisher_ = create_publisher<sensor_msgs::msg::CameraInfo>(
      vslam_common::topics::kCameraInfo, rclcpp::QoS(10));

    open_source();

    const auto period = std::chrono::duration<double>(1.0 / publish_rate_hz_);
    timer_ = create_wall_timer(
      std::chrono::duration_cast<std::chrono::nanoseconds>(period),
      [this]() { publish_next_frame(); });
  }

private:
  void open_source()
  {
    if (source_type_ == "image_sequence") {
      image_paths_ = collect_image_paths(source_uri_);
      if (image_paths_.empty()) {
        throw std::invalid_argument(
          "Parameter 'source_uri' must point to an image file or directory with images");
      }
      RCLCPP_INFO(get_logger(), "Loaded %zu image source(s)", image_paths_.size());
      return;
    }

    if (source_type_ == "video") {
      video_capture_ = std::make_unique<cv::VideoCapture>();
      video_capture_->open(source_uri_);
      if (!video_capture_->isOpened()) {
        throw std::invalid_argument("Unable to open video source_uri: " + source_uri_);
      }
      RCLCPP_INFO(get_logger(), "Opened video source: %s", source_uri_.c_str());
      return;
    }

    throw std::invalid_argument(
      "Unsupported source_type '" + source_type_ + "'. Supported: image_sequence, video");
  }

  bool read_next_frame(cv::Mat & frame)
  {
    if (source_type_ == "image_sequence") {
      return read_next_image_sequence_frame(frame);
    }

    return read_next_video_frame(frame);
  }

  bool read_next_image_sequence_frame(cv::Mat & frame)
  {
    for (std::size_t attempt = 0; attempt < image_paths_.size(); ++attempt) {
      const auto path = image_paths_[image_index_];
      image_index_ = (image_index_ + 1U) % image_paths_.size();

      frame = cv::imread(path, cv::IMREAD_UNCHANGED);
      if (!frame.empty()) {
        return true;
      }

      RCLCPP_WARN(get_logger(), "Skipping unreadable image: %s", path.c_str());
    }

    return false;
  }

  bool read_next_video_frame(cv::Mat & frame)
  {
    if (!video_capture_) {
      return false;
    }

    if (video_capture_->read(frame) && !frame.empty()) {
      return true;
    }

    video_capture_->set(cv::CAP_PROP_POS_FRAMES, 0.0);
    return video_capture_->read(frame) && !frame.empty();
  }

  void publish_next_frame()
  {
    cv::Mat frame;
    if (!read_next_frame(frame)) {
      RCLCPP_WARN_THROTTLE(
        get_logger(), *get_clock(), 5000,
        "No readable camera frame is currently available");
      return;
    }

    std_msgs::msg::Header header;
    header.stamp = now();
    header.frame_id = frame_id_;

    image_publisher_->publish(make_image_message(frame, header));
    camera_info_publisher_->publish(make_camera_info_message(frame, header));
    ++published_frame_count_;
  }

  std::string source_type_;
  std::string source_uri_;
  std::string frame_id_;
  double publish_rate_hz_{30.0};
  uint64_t published_frame_count_{0};

  std::vector<std::string> image_paths_;
  std::size_t image_index_{0};
  std::unique_ptr<cv::VideoCapture> video_capture_;

  rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr image_publisher_;
  rclcpp::Publisher<sensor_msgs::msg::CameraInfo>::SharedPtr camera_info_publisher_;
  rclcpp::TimerBase::SharedPtr timer_;
};

}  // namespace vslam_camera

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);

  try {
    rclcpp::spin(std::make_shared<vslam_camera::CameraSourceNode>());
  } catch (const std::exception & error) {
    RCLCPP_FATAL(rclcpp::get_logger("vslam_camera_node"), "%s", error.what());
    rclcpp::shutdown();
    return 1;
  }

  rclcpp::shutdown();
  return 0;
}
