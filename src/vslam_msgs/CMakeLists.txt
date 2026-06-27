cmake_minimum_required(VERSION 3.5)
project(vslam_msgs)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

find_package(ament_cmake REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(std_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(builtin_interfaces REQUIRED)

rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/FeaturePoint.msg"
  "msg/FeatureArray.msg"
  "msg/Match.msg"
  "msg/MatchArray.msg"
  "msg/RelativePose.msg"
  "msg/FrameStats.msg"
  "msg/OptimizerStats.msg"
  DEPENDENCIES
    std_msgs
    geometry_msgs
    builtin_interfaces
)

ament_export_dependencies(rosidl_default_runtime)
ament_package()
