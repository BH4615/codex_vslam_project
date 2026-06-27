# Implementation Plan

## Current Starting Point

The project directory is currently an empty planning workspace, not a complete ROS2 workspace.

Observed state:

| Check | Result |
| --- | --- |
| Workspace root | `/home/nvidia/codex_vslam_project` |
| `src/` directory | Missing |
| ROS2 packages | None |
| `package.xml` files | None |
| Project `CMakeLists.txt` files | None |
| Existing C++ code | None |
| Existing launch files | None |

Before implementation begins, the project needs a standard ROS2 workspace layout:

```text
codex_vslam_project/
  src/
    <ros2 packages>
```

All implementation stages must preserve:

```bash
colcon build --symlink-install
```

## Implementation Principles

- Keep each step small and buildable.
- Add interfaces before adding multiple implementations.
- Add one working baseline before optional backends.
- Keep visualization in `vslam_viz`, not inside logic nodes.
- Use startup/launch parameters first; runtime parameter mutation can come later.
- Avoid mandatory dependencies on CUDA, g2o, Ceres, or GTSAM until their stages.
- Prefer standard ROS messages where they are enough.
- Add custom messages only where the VO/VSLAM pipeline needs structured data.

## Stage 1: Workspace And Core Contracts

Goal: create a minimal ROS2 workspace foundation without algorithm implementation.

Packages:

- `vslam_msgs`
- `vslam_common`
- `vslam_bringup`

Tasks:

- Create `src/` directory.
- Create the three initial packages.
- Add minimal custom messages:
  - `FeaturePoint`
  - `FeatureArray`
  - `Match`
  - `MatchArray`
  - `RelativePose`
  - `FrameStats`
  - `OptimizerStats`
- Add `vslam_common` with shared constants, small parameter helpers, and common type aliases only if needed.
- Add a bringup launch file that declares `use_intra_process_comms`.
- Keep all optional dependencies disabled.

Completion criteria:

- `colcon build --symlink-install` succeeds.
- `ros2 interface show vslam_msgs/msg/FeatureArray` succeeds after sourcing `install/setup.bash`.
- No logic nodes are required yet.
- No visualization nodes are required yet.
- No CUDA/g2o/Ceres/GTSAM dependency is required.

Suggested build command:

```bash
colcon build --symlink-install
```

Suggested verification commands:

```bash
source install/setup.bash
ros2 interface list | grep vslam_msgs
ros2 launch vslam_bringup vslam_pipeline.launch.py
```

## Stage 2: Camera Source Baseline

Goal: add a simple image publisher that establishes the input contract.

Packages:

- `vslam_camera`

Tasks:

- Add `vslam_camera_node`.
- Publish `/camera/image`.
- Publish `/camera/camera_info`.
- Support startup parameters:
  - `source_type`
  - `source_uri`
  - `frame_id`
  - `publish_rate_hz`
- Start with one simple source mode, preferably image sequence or video file using OpenCV.
- Add launch integration in `vslam_bringup`.

Completion criteria:

- `colcon build --symlink-install` succeeds.
- Node starts from launch.
- `/camera/image` is visible with `ros2 topic echo --once /camera/image/header`.
- `/camera/camera_info` is visible with `ros2 topic echo --once /camera/camera_info`.
- No feature extraction code exists in this package.
- No debug image overlay is produced by this package.

## Stage 3: Feature Interface And OpenCV ORB Baseline

Goal: add the first replaceable algorithm component.

Packages:

- `vslam_feature`

Tasks:

- Define `FeatureExtractor` interface.
- Define `FeatureExtractorFactory`.
- Implement `algorithm=orb`, `backend=opencv`.
- Add `vslam_feature_node`.
- Subscribe to `/camera/image`.
- Publish `/features`.
- Publish `/feature/stats`.
- Add startup parameters:
  - `algorithm`
  - `backend`
  - `max_features`

Completion criteria:

- `colcon build --symlink-install` succeeds.
- Pipeline can run camera plus feature node.
- `/features` publishes one message per accepted image.
- `/feature/stats` includes algorithm, backend, keypoint count, and elapsed time.
- Unsupported algorithm/backend combinations fail with a clear startup error.
- Feature node does not publish debug images.

## Stage 4: Feature Visualization

Goal: verify features visually without adding visualization logic to the feature node.

Packages:

- `vslam_viz`

Tasks:

- Add `vslam_viz_camera_node`.
- Add `vslam_viz_feature_node`.
- Subscribe to `/camera/image` and `/features`.
- Render feature overlays locally.
- Either show an OpenCV window or publish a visualization image topic, depending on Jetson display constraints.

Completion criteria:

- `colcon build --symlink-install` succeeds.
- Camera visualization works independently.
- Feature overlay works by subscribing to image and feature topics.
- `vslam_feature_node` remains free of debug image code.

## Stage 5: Matcher Interface And OpenCV BF Baseline

Goal: add frame-to-frame descriptor matching.

Packages:

- `vslam_matcher`

Tasks:

- Define `FeatureMatcher` interface.
- Define `FeatureMatcherFactory`.
- Implement `algorithm=bf_hamming`, `backend=opencv`.
- Add `vslam_matcher_node`.
- Subscribe to `/features`.
- Internally buffer previous and current feature frames.
- Publish `/matches`.
- Publish `/matcher/stats`.
- Add startup parameters:
  - `algorithm`
  - `backend`
  - `cross_check`

Completion criteria:

- `colcon build --symlink-install` succeeds.
- `/matches` publishes after at least two feature frames.
- `/matcher/stats` includes match count, retained count, and elapsed time.
- Unsupported matcher combinations fail clearly.
- Matcher node does not subscribe to raw image unless required for a future algorithm.
- Matcher node does not create debug images.

## Stage 6: Match Visualization

Goal: inspect matches outside matcher logic.

Packages:

- `vslam_viz`

Tasks:

- Add `vslam_viz_match_node`.
- Subscribe to `/camera/image`, `/features`, and `/matches`.
- Render match overlays locally.

Completion criteria:

- `colcon build --symlink-install` succeeds.
- Match visualization can be started independently.
- Matcher node remains visualization-free.

## Stage 7: Pose Estimation Baseline

Goal: estimate relative camera motion from matched features.

Packages:

- `vslam_pose`

Tasks:

- Define `PoseEstimator` interface.
- Define `PoseEstimatorFactory`.
- Implement `algorithm=essential`, `backend=opencv`.
- Add `vslam_pose_node`.
- Subscribe to:
  - `/features`
  - `/matches`
  - `/camera/camera_info`
- Publish:
  - `/relative_pose`
  - `/pose/stats`
- Add startup parameters:
  - `algorithm`
  - `backend`
  - `ransac_threshold`

Completion criteria:

- `colcon build --symlink-install` succeeds.
- `/relative_pose` publishes when enough valid matches exist.
- `/pose/stats` reports inlier count and elapsed time.
- Pose estimator handles insufficient matches without crashing.
- Unsupported pose combinations fail clearly.

## Stage 8: Trajectory Accumulation

Goal: accumulate relative poses into odometry and path outputs.

Packages:

- `vslam_trajectory`

Tasks:

- Add `vslam_trajectory_node`.
- Subscribe to `/relative_pose`.
- Publish `/vo/odom`.
- Publish `/vo/path`.
- Optionally publish TF controlled by `publish_tf`.
- Add startup parameters:
  - `world_frame_id`
  - `publish_tf`

Completion criteria:

- `colcon build --symlink-install` succeeds.
- `/vo/odom` and `/vo/path` publish from incoming relative poses.
- Path grows monotonically while valid relative poses arrive.
- TF is disabled by default and only enabled by parameter.

## Stage 9: Optimizer Interface And None Backend

Goal: establish the optimizer package and baseline pass-through behavior.

Packages:

- `vslam_optimizer`

Tasks:

- Define `TrajectoryOptimizer` interface.
- Define `TrajectoryOptimizerFactory`.
- Implement `optimizer=none`.
- Add stub classes or factory error paths for:
  - `custom`
  - `g2o`
  - `ceres`
  - `gtsam`
- Add `vslam_optimizer_node`.
- Subscribe to:
  - `/relative_pose`
  - `/vo/path`
- Publish:
  - `/optimized_path`
  - optional `/optimized_odom` later
  - `/optimizer/stats`
- Add startup parameters:
  - `optimizer`
  - `window_size`
  - `optimize_rate_hz`

Completion criteria:

- `colcon build --symlink-install` succeeds.
- `optimizer=none` republishes `/vo/path` as `/optimized_path`.
- `/optimizer/stats` reports backend, input pose count, output pose count, and elapsed time.
- Requesting `g2o`, `ceres`, or `gtsam` before enabling dependencies fails with a clear message.
- No optional optimizer library is required to build.

## Stage 10: Trajectory Visualization

Goal: compare raw and optimized trajectories visually.

Packages:

- `vslam_viz`

Tasks:

- Add `vslam_viz_pose_node`.
- Add `vslam_viz_trajectory_node`.
- Subscribe to:
  - `/relative_pose`
  - `/vo/path`
  - optional `/optimized_path`
- Render or publish trajectory comparison output.

Completion criteria:

- `colcon build --symlink-install` succeeds.
- Raw trajectory can be viewed.
- Optimized trajectory can be overlaid when available.
- Visualization can run without optimizer by treating `/optimized_path` as optional.

## Stage 11: Custom Algorithm Experiments

Goal: add learning-oriented custom implementations after the OpenCV baseline works.

Candidate additions:

- `vslam_feature`: custom FAST/BRIEF or simple detector/descriptor experiments.
- `vslam_matcher`: custom brute-force Hamming distance matcher.
- `vslam_pose`: custom essential matrix or PnP experiments.
- `vslam_optimizer`: custom windowed pose smoothing or small pose graph optimizer.

Completion criteria:

- Each custom implementation is selectable by startup parameters.
- Each custom implementation can be compared against the OpenCV baseline.
- Existing OpenCV behavior remains unchanged.
- Tests or sample runs cover both baseline and custom paths.

## Stage 12: Optional External Optimizers

Goal: add external optimizer backends without making them mandatory.

Backends:

- `g2o`
- `ceres`
- `gtsam`

Tasks:

- Add CMake options:
  - `VSLAM_ENABLE_G2O`
  - `VSLAM_ENABLE_CERES`
  - `VSLAM_ENABLE_GTSAM`
- Add dependency discovery only when the corresponding option is enabled.
- Implement adapter classes behind the `TrajectoryOptimizer` interface.
- Keep `optimizer=none` available in every build.

Completion criteria:

- Default build still succeeds without g2o, Ceres, or GTSAM.
- Enabling an optimizer backend either builds successfully or fails during CMake configure with a clear missing dependency message.
- Runtime factory reports disabled backends clearly.
- All optimizer backends publish the same output topics.

## Stage 13: CUDA Backend Experiments

Goal: compare CPU/OpenCV implementations with CUDA implementations.

Candidate packages:

- `vslam_feature`
- `vslam_matcher`
- Later `vslam_pose` if useful

Tasks:

- Add `VSLAM_ENABLE_CUDA` CMake option.
- Add CUDA-specific implementations behind existing interfaces.
- Keep CPU/OpenCV as the default path.
- Add timing fields to stats messages if not already sufficient.

Completion criteria:

- Default build works without CUDA-specific code paths.
- CUDA build works on Jetson when enabled.
- Backend selection remains parameter-driven.
- Stats allow CPU/OpenCV/custom/CUDA comparisons.

## Package Contract Summary

| Package | Responsibility | Topics | Key Parameters | Completion Signal |
| --- | --- | --- | --- | --- |
| `vslam_msgs` | Pipeline message definitions. | None | None | Interfaces visible through `ros2 interface list`. |
| `vslam_common` | Shared utilities and common types. | None | None | Library builds and is consumed by other packages. |
| `vslam_camera` | Publish camera image and camera info. | Publishes `/camera/image`, `/camera/camera_info` | `source_type`, `source_uri`, `frame_id`, `publish_rate_hz` | Camera topics publish valid headers. |
| `vslam_feature` | Extract features through interface/factory. | Subscribes `/camera/image`; publishes `/features`, `/feature/stats` | `algorithm`, `backend`, `max_features` | Feature and stats topics publish. |
| `vslam_matcher` | Match descriptors through interface/factory. | Subscribes `/features`; publishes `/matches`, `/matcher/stats` | `algorithm`, `backend`, `cross_check` | Matches publish after two frames. |
| `vslam_pose` | Estimate relative pose through interface/factory. | Subscribes `/features`, `/matches`, `/camera/camera_info`; publishes `/relative_pose`, `/pose/stats` | `algorithm`, `backend`, `ransac_threshold` | Relative pose publishes for valid matches. |
| `vslam_trajectory` | Accumulate poses into odometry/path. | Subscribes `/relative_pose`; publishes `/vo/odom`, `/vo/path`, optional TF | `world_frame_id`, `publish_tf` | Path grows from relative poses. |
| `vslam_optimizer` | Optimize or pass through trajectory. | Subscribes `/relative_pose`, `/vo/path`; publishes `/optimized_path`, `/optimizer/stats` | `optimizer`, `window_size`, `optimize_rate_hz` | `optimizer=none` pass-through works. |
| `vslam_viz` | Render overlays and trajectory views. | Subscribes image/result topics | Visualization-specific output options | Visual outputs work without modifying logic nodes. |
| `vslam_bringup` | Launch and composition configuration. | Starts selected nodes | `use_intra_process_comms` | Launch files start selected pipeline stages. |

## First Recommended Implementation Step

Start with Stage 1 only.

Reason:

- The workspace currently has no ROS2 packages.
- Message and package contracts must exist before node implementations can build cleanly.
- A minimal foundation lets every later package depend on stable names.
- It avoids prematurely committing to feature/matcher/pose implementation details.

Do not start by implementing ORB, matching, pose estimation, or optimizer math. First make the workspace build with the core message and bringup contracts.

Expected first change set:

```text
src/vslam_msgs/
src/vslam_common/
src/vslam_bringup/
```

Expected first validation:

```bash
colcon build --symlink-install
source install/setup.bash
ros2 interface list | grep vslam_msgs
```
