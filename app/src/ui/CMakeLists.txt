# Copyright (c) 2025 ZSWatch Project
# SPDX-License-Identifier: Apache-2.0

target_sources(app PRIVATE zsw_overlay_manager.c)
target_sources_ifdef(CONFIG_ZSW_UI_CONTROLLER app PRIVATE zsw_ui_controller.c)

add_subdirectory(watchfaces)
add_subdirectory(overlay)

include_directories(watchfaces)
