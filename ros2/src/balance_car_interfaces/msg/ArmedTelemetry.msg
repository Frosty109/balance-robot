# One armed telemetry row from the STM32, in wire units; header.stamp is host receipt time.
std_msgs/Header header

uint32 uptime_ms
# Pitch in hundredths of a degree.
int32 angle_cdeg
# Yaw rate in tenths of a degree per second: one sample at print time, not a window average.
int32 yaw_rate_ddeg_s

int32 target_velocity_mm_s
int32 target_yaw_rate_ddeg_s

int32 balance_effort
int32 velocity_integral
int32 turn_effort
int32 left_effort
int32 right_effort

# Encoder counts summed over the row's window; forward is positive on both wheels.
int32 left_encoder_counts
int32 right_encoder_counts

uint32 max_poll_ms
