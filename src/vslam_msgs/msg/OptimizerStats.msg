# Trajectory optimizer diagnostics.

std_msgs/Header header

string optimizer
string backend

uint32 input_pose_count
uint32 output_pose_count
uint32 relative_constraint_count
uint32 loop_constraint_count
uint32 iteration_count

float64 initial_cost
float64 final_cost
float64 elapsed_ms

bool converged
bool success
string status
