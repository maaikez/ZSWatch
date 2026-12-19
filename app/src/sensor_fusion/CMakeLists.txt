# Copyright (c) 2025 ZSWatch Project, Leonardo Bispo, Jakob Krantz
# SPDX-License-Identifier: Apache-2.0

if(CONFIG_ZSW_SENSOR_FUSION)
    target_sources(app PRIVATE zsw_sensor_fusion.c)
    zephyr_include_directories(${PROJECT_SOURCE_DIR}/src/ext_drivers/fusion/Fusion)
    zephyr_sources(${PROJECT_SOURCE_DIR}/src/ext_drivers/fusion/Fusion/FusionOffset.c)
    zephyr_sources(${PROJECT_SOURCE_DIR}/src/ext_drivers/fusion/Fusion/FusionCompass.c)
    zephyr_sources(${PROJECT_SOURCE_DIR}/src/ext_drivers/fusion/Fusion/FusionAhrs.c)
endif()
