# One descriptor match between two FeatureArray messages.
#
# query_index refers to the previous/source feature array.
# train_index refers to the current/target feature array.

uint32 query_index
uint32 train_index
float32 distance
bool is_inlier
