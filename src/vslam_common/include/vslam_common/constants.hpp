#ifndef VSLAM_COMMON__CONSTANTS_HPP_
#define VSLAM_COMMON__CONSTANTS_HPP_

namespace vslam_common
{
namespace topics
{

constexpr char kCameraImage[] = "/camera/image";
constexpr char kCameraInfo[] = "/camera/camera_info";
constexpr char kFeatures[] = "/features";
constexpr char kFeatureStats[] = "/feature/stats";
constexpr char kMatches[] = "/matches";
constexpr char kMatcherStats[] = "/matcher/stats";
constexpr char kRelativePose[] = "/relative_pose";
constexpr char kPoseStats[] = "/pose/stats";
constexpr char kOdometry[] = "/vo/odom";
constexpr char kPath[] = "/vo/path";
constexpr char kOptimizedPath[] = "/optimized_path";
constexpr char kOptimizerStats[] = "/optimizer/stats";

}  // namespace topics

namespace frames
{

constexpr char kCamera[] = "camera";
constexpr char kOdom[] = "odom";

}  // namespace frames

namespace stages
{

constexpr char kCamera[] = "camera";
constexpr char kFeature[] = "feature";
constexpr char kMatcher[] = "matcher";
constexpr char kPose[] = "pose";
constexpr char kTrajectory[] = "trajectory";
constexpr char kOptimizer[] = "optimizer";

}  // namespace stages
}  // namespace vslam_common

#endif  // VSLAM_COMMON__CONSTANTS_HPP_
