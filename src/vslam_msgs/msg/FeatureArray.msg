# Feature set extracted from one camera frame.
#
# Descriptors are stored as row-major raw bytes so different OpenCV/custom
# descriptor layouts can share one transport message. The consumer should use:
# - descriptor_rows
# - descriptor_cols
# - descriptor_type
# - descriptor_data
# to reconstruct the descriptor matrix.

std_msgs/Header header

uint32 frame_id
string algorithm
string backend

FeaturePoint[] points

uint32 image_width
uint32 image_height

uint32 descriptor_rows
uint32 descriptor_cols
string descriptor_type
uint8[] descriptor_data
