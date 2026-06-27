# Generic per-frame processing statistics.
#
# stage examples:
# - feature
# - matcher
# - pose
# - trajectory

std_msgs/Header header

uint32 frame_id
string stage
string algorithm
string backend

uint32 input_count
uint32 output_count
uint32 inlier_count

float64 elapsed_ms
bool success
string status
