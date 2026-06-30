from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.actions import LogInfo
from launch.substitutions import LaunchConfiguration


def generate_launch_description():
    use_intra_process_comms = LaunchConfiguration("use_intra_process_comms")

    return LaunchDescription([
        DeclareLaunchArgument(
            "use_intra_process_comms",
            default_value="false",
            description="Enable ROS 2 intra-process communication for pipeline nodes.",
        ),
        LogInfo(msg=[
            "vslam_pipeline launch ready. use_intra_process_comms=",
            use_intra_process_comms,
        ]),
    ])
