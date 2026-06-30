from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.actions import LogInfo
from launch.substitutions import PathJoinSubstitution
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    use_intra_process_comms = LaunchConfiguration("use_intra_process_comms")
    camera_source_type = LaunchConfiguration("camera_source_type")
    camera_source_uri = LaunchConfiguration("camera_source_uri")
    camera_frame_id = LaunchConfiguration("camera_frame_id")
    camera_publish_rate_hz = LaunchConfiguration("camera_publish_rate_hz")

    default_camera_source_uri = PathJoinSubstitution([
        FindPackageShare("vslam_camera"),
        "resources",
        "test_images",
    ])

    return LaunchDescription([
        DeclareLaunchArgument(
            "use_intra_process_comms",
            default_value="false",
            description="Enable ROS 2 intra-process communication for pipeline nodes.",
        ),
        DeclareLaunchArgument(
            "camera_source_type",
            default_value="image_sequence",
            description="Camera source type passed to vslam_camera_node.",
        ),
        DeclareLaunchArgument(
            "camera_source_uri",
            default_value=default_camera_source_uri,
            description="Image file, image directory, or video file passed to vslam_camera_node.",
        ),
        DeclareLaunchArgument(
            "camera_frame_id",
            default_value="camera",
            description="Frame id used in camera message headers.",
        ),
        DeclareLaunchArgument(
            "camera_publish_rate_hz",
            default_value="30.0",
            description="Camera source publish rate.",
        ),
        LogInfo(msg=[
            "vslam_pipeline launch ready. use_intra_process_comms=",
            use_intra_process_comms,
        ]),
        Node(
            package="vslam_camera",
            executable="vslam_camera_node",
            name="vslam_camera_node",
            output="screen",
            parameters=[{
                "source_type": camera_source_type,
                "source_uri": camera_source_uri,
                "frame_id": camera_frame_id,
                "publish_rate_hz": camera_publish_rate_hz,
                "use_intra_process_comms": use_intra_process_comms,
            }],
        ),
    ])
