#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/logging/log.h>
#include <lvgl.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

/*
 * 显式声明外部内建字体。
 * UNSCII_8 字体在 prj.conf 中开启后，其 C 源码会被无缝编译进 LVGL 静态库中，
 * 不会再引发链接器的 undefined reference 错误。
 */
LV_FONT_DECLARE(lv_font_unscii_8);

int main(void)
{
    // 从设备树的 chosen 节点动态获取显示屏实例（支持多板管理）
    const struct device *display_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));

    if (!device_is_ready(display_dev)) {
        LOG_ERR("SSD1306 device is not ready!");
        return -ENODEV;
    }

    LOG_INF("Initializing LVGL with UNSCII_8 crisp font...");

    // 创建文本标签
    lv_obj_t *hello_label = lv_label_create(lv_scr_act());
    lv_label_set_text(hello_label, "hello, gemini");

    // 将锐利微型点阵字体分配给当前的 label 组件
    lv_obj_set_style_text_font(hello_label, &lv_font_unscii_8, 0);

    // 将文本在 128x64 的屏幕上居中对齐
    lv_obj_align(hello_label, LV_ALIGN_CENTER, 0, 0);

    // 触发单次强刷以完成页面构建
    lv_task_handler();
    LOG_INF("OLED initial render done.");

    while (1) {
        // 稳定保持亮起并显示 5 秒
        k_msleep(5000);

        LOG_INF("OLED entering sleep mode...");
        // 软断电休眠：向 SSD1306 发送 0xAE 指令，电荷泵停止工作，功耗降至最低
        if (display_blanking_on(display_dev) != 0) {
            LOG_WRN("Blanking ON failed");
        }

        // 保持休眠状态 5 秒
        k_msleep(5000);

        LOG_INF("OLED waking up...");
        // 恢复供电唤醒：向 SSD1306 发送 0xAF 指令，重新点亮发光面板
        if (display_blanking_off(display_dev) != 0) {
            LOG_WRN("Blanking OFF failed");
        } else {
            // 关键：屏幕苏醒后，将画布标记为全屏脏区域，并强制触发重绘，防止醒来后黑屏
            lv_obj_invalidate(lv_scr_act());
            lv_task_handler();
        }
    }

    return 0;
}
