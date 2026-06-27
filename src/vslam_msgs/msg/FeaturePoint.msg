# One detected image feature/keypoint.
#
# Coordinate fields follow OpenCV keypoint conventions:
# - x, y are pixel coordinates in the source image.
# - size is the meaningful keypoint diameter in pixels.
# - angle is in degrees. Use -1 when orientation is unavailable.
# - response is detector-specific strength.
# - octave is pyramid layer. Use 0 when not applicable.
# - class_id is an optional detector/tracker id. Use -1 when unset.

float32 x
float32 y
float32 size
float32 angle
float32 response
int32 octave
int32 class_id
