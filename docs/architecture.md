# Visual Odometry / VSLAM Architecture

## Current Workspace State

Checked directory: `/home/nvidia/codex_vslam_project`

Current state:

| Item | Status | Notes |
| --- | --- | --- |
| ROS2 workspace root | Not initialized | No `src/` directory exists yet. |
| ROS2 packages | None | No `package.xml` files were found. |
| Build files | None | No project `CMakeLists.txt` files were found. |
| Git repository | Not valid yet | A `.git` directory exists, but Git does not recognize this directory as a repository. |
| Existing project files | None | Only `.agents`, `.codex`, `.git`, and `docs/` are present. |

Recommended ROS2 workspace structure:

```text
codex_vslam_project/
  src/
    vslam_msgs/
    vslam_common/
    vslam_camera/
    vslam_feature/
    vslam_matcher/
    vslam_pose/
    vslam_trajectory/
    vslam_optimizer/
    vslam_viz/
    vslam_bringup/
  docs/
    architecture.md
    implementation_plan.md
```

The workspace should be built from the root with:

```bash
colcon build --symlink-install
```

## Design Goals

This project is a modular C++17 ROS2 Foxy learning system for visual odometry and VSLAM experiments on Jetson AGX Xavier.

Primary goals:

- Process camera frames through feature extraction, feature matching, pose estimation, trajectory accumulation, and trajectory optimization.
- Keep algorithm choice separate from backend choice.
- Allow CPU, OpenCV, custom, and future CUDA implementations to be compared under stable interfaces.
- Allow optimizer backends `none`, `custom`, `g2o`, `ceres`, and `gtsam` to be compared under a common interface.
- Keep visualization outside logic nodes.
- Make every implementation stage small, buildable, and testable.
- Keep ROS2 intra-process communication controlled by launch/startup parameters.

Terminology:

| Term | Meaning | Examples |
| --- | --- | --- |
| `algorithm` | The mathematical or procedural method being used. | `orb`, `sift`, `fast_brief`, `bf_hamming`, `flann`, `essential`, `pnp` |
| `backend` | The implementation provider or execution environment for an algorithm. | `opencv`, `custom`, `cpu`, `cuda` |
| `optimizer` | The trajectory or pose graph optimization engine. | `none`, `custom`, `g2o`, `ceres`, `gtsam` |

## High-Level Pipeline

```text
vslam_camera
  /camera/image
  /camera/camera_info
        |
        v
vslam_feature
  /features
  /feature/stats
        |
        v
vslam_matcher
  /matches
  /matcher/stats
        |
        v
vslam_pose
  /relative_pose
  /pose/stats
        |
        v
vslam_trajectory
  /vo/odom
  /vo/path
  optional /tf
        |
        v
vslam_optimizer
  /optimized_path
  optional /optimized_odom
  /optimizer/stats
```

Visualization nodes subscribe to camera and result topics and render overlays independently:

```text
vslam_viz_camera_node      subscribes /camera/image
vslam_viz_feature_node     subscribes /camera/image, /features
vslam_viz_match_node       subscribes /camera/image, /features, /matches
vslam_viz_pose_node        subscribes /relative_pose
vslam_viz_trajectory_node  subscribes /vo/path, optional /optimized_path
```

Logic nodes must not create debug images. They publish structured results and lightweight stats. Visualization nodes are responsible for overlays, rendered images, windows, or future RViz markers.

## Package Responsibilities

| Package | Responsibility | Main Public API |
| --- | --- | --- |
| `vslam_msgs` | Custom message and service definitions for features, matches, pose stats, optimizer stats, and future landmarks/keyframes. | ROS2 `.msg` files |
| `vslam_common` | Shared types, parameter helpers, timing utilities, conversions, and common factory patterns. | C++ headers/library |
| `vslam_camera` | Camera/image source abstraction. Initially publish image and camera info from a simple source. Later support camera drivers, bags, datasets. | `vslam_camera_node` |
| `vslam_feature` | Feature extraction node plus extractor interface/factory. | `FeatureExtractor` interface |
| `vslam_matcher` | Descriptor matching node plus matcher interface/factory. | `FeatureMatcher` interface |
| `vslam_pose` | Relative pose estimation from matched features and camera intrinsics. | `PoseEstimator` interface |
| `vslam_trajectory` | Integrate relative poses into odometry/path and optionally publish TF. | Trajectory accumulation node |
| `vslam_optimizer` | Optimize trajectory or pose graph using configurable optimizer backend. | `TrajectoryOptimizer` interface |
| `vslam_viz` | Visualization-only nodes for camera, feature, match, pose, and trajectory outputs. | Visualization nodes |
| `vslam_bringup` | Launch files and pipeline composition parameters, including intra-process communication switch. | Launch files |

## Topic Contract

| Package / Node | Subscribes | Publishes | Notes |
| --- | --- | --- | --- |
| `vslam_camera_node` | None initially | `/camera/image`, `/camera/camera_info` | Source can be camera, video file, image sequence, or bag later. |
| `vslam_feature_node` | `/camera/image` | `/features`, `/feature/stats` | Publishes structured keypoints/descriptors metadata. |
| `vslam_matcher_node` | `/features` | `/matches`, `/matcher/stats` | Needs previous/current feature buffering internally. |
| `vslam_pose_node` | `/features`, `/matches`, `/camera/camera_info` | `/relative_pose`, `/pose/stats` | Uses camera model and matches to estimate frame-to-frame transform. |
| `vslam_trajectory_node` | `/relative_pose` | `/vo/odom`, `/vo/path`, optional `/tf` | Accumulates pose in a selected world frame. |
| `vslam_optimizer_node` | `/relative_pose`, `/vo/path` | `/optimized_path`, optional `/optimized_odom`, `/optimizer/stats` | Starts with pass-through/no-op optimizer. |
| `vslam_viz_camera_node` | `/camera/image` | Optional visualization image/window | Visualization only. |
| `vslam_viz_feature_node` | `/camera/image`, `/features` | Optional overlay image/window | Creates feature overlays locally. |
| `vslam_viz_match_node` | `/camera/image`, `/features`, `/matches` | Optional overlay image/window | Creates match overlays locally. |
| `vslam_viz_pose_node` | `/relative_pose` | Optional text/marker output | Visualization only. |
| `vslam_viz_trajectory_node` | `/vo/path`, optional `/optimized_path` | Optional marker/image/window | Visualization only. |

## Message Plan

Use standard ROS messages when they are sufficient:

| Data | Recommended Message |
| --- | --- |
| Camera image | `sensor_msgs/msg/Image` |
| Camera model | `sensor_msgs/msg/CameraInfo` |
| Odometry | `nav_msgs/msg/Odometry` |
| Path | `nav_msgs/msg/Path` |
| Relative pose | `geometry_msgs/msg/PoseStamped` initially, custom message later if covariance/inliers are needed |
| TF | `tf2_msgs/msg/TFMessage` through `tf2_ros` |

Use `vslam_msgs` for pipeline-specific data:

| Message | Purpose | Initial Fields |
| --- | --- | --- |
| `FeatureArray` | Keypoints and descriptor metadata for one frame. | `std_msgs/Header header`, `uint32 frame_id`, keypoint arrays, descriptor encoding metadata |
| `FrameStats` | Generic per-frame processing stats for feature, matcher, pose, and trajectory stages. | frame id, stage, algorithm, backend, input/output/inlier counts, elapsed ms, status |
| `MatchArray` | Matches between two feature frames. | previous/current frame id, query/train indices, distance, inlier flag later |
| `RelativePose` | Relative pose estimate and pose diagnostics between two frames. | previous/current frame id, transform, covariance, match count, inlier count, errors, valid flag |
| `OptimizerStats` | Optimizer diagnostics. | backend, input poses, output poses, iterations, elapsed ms, cost if available |

Early stages can keep messages minimal. Add fields only when a downstream package needs them.

## Parameters

| Package / Node | Parameter | Type | Default | Meaning |
| --- | --- | --- | --- | --- |
| `vslam_camera_node` | `source_type` | string | `camera` | `camera`, `video`, `image_sequence`, or future `bag`. |
| `vslam_camera_node` | `source_uri` | string | empty | Device path, video path, or image directory. |
| `vslam_camera_node` | `frame_id` | string | `camera` | Header frame id. |
| `vslam_camera_node` | `publish_rate_hz` | double | `30.0` | Publishing rate for non-live sources. |
| `vslam_feature_node` | `algorithm` | string | `orb` | Feature algorithm. |
| `vslam_feature_node` | `backend` | string | `opencv` | Implementation backend. |
| `vslam_feature_node` | `max_features` | int | `1000` | Target feature count. |
| `vslam_matcher_node` | `algorithm` | string | `bf_hamming` | Matcher algorithm. |
| `vslam_matcher_node` | `backend` | string | `opencv` | Matcher backend. |
| `vslam_matcher_node` | `cross_check` | bool | `true` | Enable symmetric matching where supported. |
| `vslam_pose_node` | `algorithm` | string | `essential` | Pose estimation algorithm. |
| `vslam_pose_node` | `backend` | string | `opencv` | Pose implementation backend. |
| `vslam_pose_node` | `ransac_threshold` | double | `1.0` | RANSAC threshold in pixels. |
| `vslam_trajectory_node` | `world_frame_id` | string | `odom` | Output path/odom frame. |
| `vslam_trajectory_node` | `publish_tf` | bool | `false` | Whether to publish TF. |
| `vslam_optimizer_node` | `optimizer` | string | `none` | Optimizer backend: `none`, `custom`, `g2o`, `ceres`, `gtsam`. |
| `vslam_optimizer_node` | `window_size` | int | `0` | `0` means full trajectory or pass-through depending on backend. |
| `vslam_optimizer_node` | `optimize_rate_hz` | double | `1.0` | Optimization trigger rate. |
| `vslam_bringup` | `use_intra_process_comms` | bool | `false` | Passed into node options at launch/composition time. |

Runtime parameter updates are not required initially. Treat parameters as launch/startup configuration.

## Dependencies

| Package | ROS Dependencies | External Dependencies | Internal Dependencies |
| --- | --- | --- | --- |
| `vslam_msgs` | `std_msgs`, `geometry_msgs`, `sensor_msgs`, `nav_msgs` as needed | None | None |
| `vslam_common` | `rclcpp`, `builtin_interfaces` | OpenCV only if conversion helpers require it | `vslam_msgs` optional |
| `vslam_camera` | `rclcpp`, `sensor_msgs`, `camera_info_manager` optional, `image_transport` optional | OpenCV | `vslam_common` |
| `vslam_feature` | `rclcpp`, `sensor_msgs` | OpenCV | `vslam_msgs`, `vslam_common` |
| `vslam_matcher` | `rclcpp` | OpenCV | `vslam_msgs`, `vslam_common` |
| `vslam_pose` | `rclcpp`, `sensor_msgs`, `geometry_msgs` | OpenCV | `vslam_msgs`, `vslam_common` |
| `vslam_trajectory` | `rclcpp`, `geometry_msgs`, `nav_msgs`, `tf2_ros` optional | Eigen optional | `vslam_common` |
| `vslam_optimizer` | `rclcpp`, `geometry_msgs`, `nav_msgs` | None initially; later g2o/Ceres/GTSAM optionally | `vslam_msgs`, `vslam_common` |
| `vslam_viz` | `rclcpp`, `sensor_msgs`, `nav_msgs`, `geometry_msgs` | OpenCV | `vslam_msgs`, `vslam_common` |
| `vslam_bringup` | ROS2 launch packages | None | All runtime packages |

CUDA, g2o, Ceres, and GTSAM should not be required dependencies in the first implementation stages. Add them behind CMake options later.

## Interface And Factory Pattern

Algorithm packages should expose interfaces and factories rather than creating one ROS node per algorithm.

Feature extraction:

```text
FeatureExtractor
  extract(image) -> FeatureSet

FeatureExtractorFactory
  create(algorithm, backend, params) -> FeatureExtractor
```

Matching:

```text
FeatureMatcher
  match(previous_features, current_features) -> MatchSet

FeatureMatcherFactory
  create(algorithm, backend, params) -> FeatureMatcher
```

Pose estimation:

```text
PoseEstimator
  estimate(previous_features, current_features, matches, camera_model) -> RelativePoseResult

PoseEstimatorFactory
  create(algorithm, backend, params) -> PoseEstimator
```

Trajectory optimization:

```text
TrajectoryOptimizer
  optimize(trajectory, relative_pose_edges, params) -> OptimizerResult

TrajectoryOptimizerFactory
  create(optimizer, params) -> TrajectoryOptimizer
```

Unsupported combinations should fail clearly at startup:

```text
algorithm=orb, backend=opencv      supported early
algorithm=orb, backend=cuda        planned, unsupported initially
algorithm=sift, backend=opencv     planned
optimizer=none                     supported first
optimizer=g2o                      planned, optional dependency later
```

## vslam_optimizer Role

`vslam_optimizer` is responsible for improving the accumulated trajectory using relative pose constraints and, later, loop closure constraints or landmarks.

It should not:

- Extract features.
- Match features.
- Estimate raw frame-to-frame pose.
- Create debug images.
- Own camera or visualization logic.

It should:

- Subscribe to `/relative_pose` and `/vo/path`.
- Maintain or receive the trajectory state needed by the selected optimizer.
- Produce `/optimized_path`.
- Optionally produce `/optimized_odom` for the latest optimized pose.
- Publish `/optimizer/stats`.
- Provide the same ROS topic contract regardless of optimizer backend.
- Allow optimizer backend comparison without changing upstream nodes.

Initial behavior should be `optimizer=none`, which acts as a pass-through from `/vo/path` to `/optimized_path` and publishes minimal stats.

## Optimizer Backend Structure

| Optimizer | Initial Status | Role | Dependencies | Expected Behavior |
| --- | --- | --- | --- | --- |
| `none` | Implement first | Baseline pass-through. | None | Publish input path unchanged as optimized path. |
| `custom` | Stub first, implement later | Learning implementation for simple pose graph/window smoothing. | Eigen optional | Start with small SE(3)/SE(2) optimizer experiments. |
| `g2o` | Interface only first | Compare graph optimization with g2o. | Optional g2o | Enabled only when dependency is available. |
| `ceres` | Interface only first | Compare nonlinear least squares with Ceres. | Optional Ceres Solver | Useful for residual-based custom cost functions. |
| `gtsam` | Interface only first | Compare factor graph approach. | Optional GTSAM | Useful for factor graph and incremental extensions. |

Recommended CMake option structure later:

```text
VSLAM_ENABLE_G2O=OFF
VSLAM_ENABLE_CERES=OFF
VSLAM_ENABLE_GTSAM=OFF
VSLAM_ENABLE_CUDA=OFF
```

When an optional backend is disabled or unavailable, factory creation should return a clear error message such as:

```text
Optimizer backend 'g2o' was requested, but this build was compiled without VSLAM_ENABLE_G2O.
```

## Visualization Architecture

Visualization is intentionally separated from algorithm nodes.

| Visualization Node | Inputs | Rendering Responsibility |
| --- | --- | --- |
| `vslam_viz_camera_node` | Image | Show or republish raw camera frame. |
| `vslam_viz_feature_node` | Image + features | Draw keypoints locally. |
| `vslam_viz_match_node` | Image + features + matches | Draw match lines locally. |
| `vslam_viz_pose_node` | Relative pose | Show pose values, axes, or diagnostics. |
| `vslam_viz_trajectory_node` | Raw path + optimized path | Compare trajectories. |

This prevents debug visualization from contaminating compute nodes and makes performance measurements cleaner.

## Intra-Process Communication

`vslam_bringup` should expose a launch parameter:

```text
use_intra_process_comms:=false
```

When nodes are launched as composable nodes later, this parameter should be mapped to:

```cpp
rclcpp::NodeOptions().use_intra_process_comms(use_intra_process_comms)
```

Early executable-node launch files may still declare this parameter before full composition support exists, so the public launch interface remains stable.

## First Implementation Recommendation

The best first implementation step is to create only the package skeletons and minimal buildable contracts:

1. Create `src/` and the packages `vslam_msgs`, `vslam_common`, and `vslam_bringup`.
2. Add minimal custom messages needed for early pipeline contracts.
3. Add a small `vslam_common` library with shared parameter/type definitions.
4. Add a launch file that declares `use_intra_process_comms` but does not start the full pipeline yet.
5. Verify `colcon build --symlink-install`.

This creates the foundation without committing to algorithm details too early.
