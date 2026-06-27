# Relative camera motion estimate between two frames.
#
# transform maps from the previous camera frame to the current camera frame.
# covariance is row-major 6x6 covariance for x, y, z, roll, pitch, yaw.

std_msgs/Header header

uint32 previous_frame_id
uint32 current_frame_id
string algorithm
string backend

geometry_msgs/Transform transform
float64[36] covariance

uint32 match_count
uint32 inlier_count
float64 reprojection_error
float64 epipolar_error
bool valid
