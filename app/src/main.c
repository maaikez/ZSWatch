/*
 * This file is part of ZSWatch project <https://github.com/zswatch/>.
 * Copyright (c) 2025 ZSWatch Project.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <sys/time.h>

#include <zephyr/kernel.h>
#include <zephyr/pm/device.h>
#include <zephyr/pm/policy.h>
#include <zephyr/logging/log.h>
#include <zephyr/input/input.h>
#include <zephyr/fatal.h>
#include <zephyr/sys/reboot.h>

#include <zephyr/zbus/zbus.h>
#include <zephyr/retention/bootmode.h>

#include <lvgl.h>

#include <zsw_retained_ram_storage.h>
#include <zsw_coredump.h>

#include "ui/zsw_ui.h"
#include "ui/popup/zsw_popup_window.h"
#include "zsw_ui_controller.h"

#include "sensors/zsw_imu.h"
#include "sensors/zsw_magnetometer.h"
#include "sensors/zsw_pressure_sensor.h"
#include "sensors/zsw_light_sensor.h"

#include "drivers/zsw_vibration_motor.h"
#include "drivers/zsw_display_control.h"

#include "managers/zsw_power_manager.h"
#include "managers/zsw_app_manager.h"
#include "managers/zsw_notification_manager.h"

#include "applications/altimeter/altimeter_app.h"
#include "sensors/zsw_floor_counter.h"
#include "applications/watchface/watchface_app.h"

#include <filesystem/zsw_rtt_flash_loader.h>
#include <filesystem/zsw_filesystem.h>

#include "fuel_gauge/zsw_pmic.h"
#include "managers/zsw_microphone_manager.h"

#ifdef CONFIG_APPLICATIONS_USE_VOICE_MEMO
#include "managers/zsw_recording_manager.h"
#include "ui/overlay/zsw_voice_memo_popup.h"
#endif

LOG_MODULE_REGISTER(main, CONFIG_ZSW_APP_LOG_LEVEL);

static void run_init_work(struct k_work *item);
static void print_retention_ram(void);
static void open_notification_popup(void *data);
static void on_zbus_notification_callback(const struct zbus_channel *chan);

K_WORK_DEFINE(init_work, run_init_work);

ZBUS_LISTENER_DEFINE(main_notification_lis, on_zbus_notification_callback);

static bool pending_not_open = false;

static void run_init_work(struct k_work *item)
{
    zsw_coredump_init();

    print_retention_ram();
#ifdef CONFIG_SPI_FLASH_LOADER
    if (NUM_RAW_FS_FILES != zsw_filesytem_get_num_rawfs_files()) {
        LOG_ERR("Number of rawfs files does not match the number of files in the file table: %d / %d",
                zsw_filesytem_get_num_rawfs_files(), NUM_RAW_FS_FILES);
        zsw_popup_show("Warning", "Missing files in external flash\nPlease run:\nwest upload_fs", NULL, 5, false);
    }
#endif

    LOG_INF("ZSWatch application started");
}

int main(void)
{
#ifdef CONFIG_SPI_FLASH_LOADER
    if (bootmode_check(ZSW_BOOT_MODE_RTT_FLASH_LOADER)) {
        LOG_WRN("SPI Flash Loader Boot Mode");
        zsw_rtt_flash_loader_start();
        return 0;
    } else if (bootmode_check(ZSW_BOOT_MODE_FLASH_ERASE)) {
        zsw_rtt_flash_loader_erase_external();
    }
#endif
    // The init code requires a bit of stack.
    // So in order to not increase CONFIG_MAIN_STACK_SIZE and loose
    // this RAM forever, instead re-use the system workqueue for init
    // it has the required amount of stack.
    k_work_submit(&init_work);

    return 0;
}

static void on_close_popup_notification(uint32_t id)
{
    zsw_notification_manager_remove(id);
}

static void open_notification_popup(void *data)
{
    zsw_not_mngr_notification_t *not = zsw_notification_manager_get_newest();
    if (not != NULL) {
        zsw_vibration_run_pattern(ZSW_VIBRATION_PATTERN_NOTIFICATION);
        zsw_notification_popup_show(not, on_close_popup_notification, 10);
    }
    pending_not_open = false;
}

static void on_zbus_notification_callback(const struct zbus_channel *chan)
{
    if (zsw_notification_popup_is_shown() || pending_not_open) {
        return;
    }

    if (zsw_power_manager_get_state() != ZSW_ACTIVITY_STATE_NOT_WORN_STATIONARY) {
        pending_not_open = true;
        zsw_power_manager_reset_idle_timout();
        lv_async_call(open_notification_popup, NULL);
    }
}

static void print_retention_ram(void)
{
    LOG_DBG("Boot count: %u\n", retained.boots);
    LOG_DBG("uptime_latest: %" PRIu64 "\n", retained.uptime_latest);
    LOG_DBG("Active Ticks: %" PRIu64 "\n", retained.uptime_sum);
}

#ifndef CONFIG_RESET_ON_FATAL_ERROR
void k_sys_fatal_error_handler(unsigned int reason, const z_arch_esf_t *esf)
{
    ARG_UNUSED(esf);
    ARG_UNUSED(reason);

    LOG_PANIC();

    LOG_ERR("Resetting system");
    sys_reboot(SYS_REBOOT_COLD);

    CODE_UNREACHABLE;
}
#endif
