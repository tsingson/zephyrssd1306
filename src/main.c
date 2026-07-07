#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/logging/log.h>
#include <lvgl.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

/*
 * 1. 显式声明外部更瘦的 Montserrat 8 字体。
 * 这款字体专门针对高信息密度的显示进行了点阵微调，边缘非常清晰。
 */
LV_FONT_DECLARE(lv_font_montserrat_8);

int main(void)
{
    // 从设备树的 chosen 节点动态获取显示屏实例
    const struct device *display_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));

    if (!device_is_ready(display_dev)) {
        LOG_ERR("SSD1306 device is not ready!");
        return -ENODEV;
    }

    LOG_INF("Initializing LVGL with Montserrat 8 slim font...");

    // 创建文本标签
    lv_obj_t *hello_label = lv_label_create(lv_scr_act());
    lv_label_set_text(hello_label, "hello, gemini");

    /*
     * 2. 将紧凑的变宽点阵字体赋予当前的 label 组件。
     * 由于字母变瘦，整句话会舒展在屏幕中央的同一行里。
     */
    lv_obj_set_style_text_font(hello_label, &lv_font_montserrat_8, 0);

    // 将文本在 128x64 的屏幕上完美居中对齐
    lv_obj_align(hello_label, LV_ALIGN_CENTER, 0, 0);

    // 触发单次强刷以完成页面构建
    lv_task_handler();
    LOG_INF("OLED initial render done.");

    while (1) {
        k_msleep(5000);

        LOG_INF("OLED entering sleep mode...");
        if (display_blanking_on(display_dev) != 0) {
            LOG_WRN("Blanking ON failed");
        }

        k_msleep(5000);

        LOG_INF("OLED waking up...");
        if (display_blanking_off(display_dev) != 0) {
            LOG_WRN("Blanking OFF failed");
        } else {
            lv_obj_invalidate(lv_scr_act());
            lv_task_handler();
        }
    }

    return 0;
}
