# Copyright (c) 2025 ZSWatch Project
# SPDX-License-Identifier: Apache-2.0

target_sources_ifdef(CONFIG_ZSW_IMU             app PRIVATE zsw_imu.c)
target_sources_ifdef(CONFIG_ZSW_MAGNETOMETER    app PRIVATE zsw_magnetometer.c)
target_sources_ifdef(CONFIG_ZSW_PRESSURE_SENSOR app PRIVATE zsw_pressure_sensor.c)
target_sources_ifdef(CONFIG_ZSW_LIGHT_SENSOR    app PRIVATE zsw_light_sensor.c)
target_sources_ifdef(CONFIG_ZSW_FLOOR_COUNTER   app PRIVATE zsw_floor_counter.c)
target_sources_ifdef(CONFIG_ZSW_BMI270_STEP_DEBUG app PRIVATE zsw_imu_step_debug.c)
