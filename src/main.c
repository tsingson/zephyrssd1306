#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/logging/log.h>
#include <lvgl.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

// 显式声明外部更瘦的 Montserrat 8 字体
LV_FONT_DECLARE(lv_font_montserrat_8);

int main(void)
{
    // 1. 获取物理硬件设备实例
    const struct device *display_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));

    if (!device_is_ready(display_dev)) {
        LOG_ERR("SSD1306 physical device is not ready!");
        return -ENODEV;
    }

    LOG_INF("SSD1306 physical hardware is ready.");

    /*
     * 【核心修正 1】：防崩溃睡眠等待。
     * 由于 prj.conf 中开启了 CONFIG_LV_Z_FLUSH_THREAD，LVGL 会在另一个线程中异步初始化。
     * 在这里强制延时 100ms，等待 LVGL 后台核心、屏幕渲染缓冲器彻底构建完毕，避免解引用空指针导致 EXCCAUSE 28 崩溃。
     */
    k_msleep(100);

    LOG_INF("Initializing LVGL widgets with Montserrat 8...");

    // 2. 创建文本标签
    lv_obj_t *hello_label = lv_label_create(lv_scr_act());
    if (hello_label == NULL) {
        LOG_ERR("Failed to create LVGL label! Memory or initialization issue.");
        return -ENOMEM;
    }

    // 设置文本
    lv_label_set_text(hello_label, "hello, gemini");

    // 将紧凑的变宽点阵字体赋予当前的 label 组件
    lv_obj_set_style_text_font(hello_label, &lv_font_montserrat_8, 0);

    // 将文本在 128x64 的屏幕上完美居中对齐
    lv_obj_align(hello_label, LV_ALIGN_CENTER, 0, 0);

    /*
     * 【核心修正 2】：防花屏全屏清空。
     * 强行将当前全屏标记为“全脏区域”，促使后台渲染线程立即生成全黑（0x00）背景数据，
     * 压制和冲刷掉 SSD1306 硬件上电时随机产生的乱码雪花点。
     */
    lv_obj_invalidate(lv_scr_act());

    LOG_INF("OLED interface initialized safely.");

    while (1) {
        // 稳定保持亮起并显示 5 秒
        k_msleep(5000);

        LOG_INF("OLED entering sleep mode...");
        // 软断电休眠：停止电荷泵
        if (display_blanking_on(display_dev) != 0) {
            LOG_WRN("Blanking ON failed");
        }

        // 保持休眠状态 5 秒
        k_msleep(5000);

        LOG_INF("OLED waking up...");
        // 恢复供电唤醒
        if (display_blanking_off(display_dev) != 0) {
            LOG_WRN("Blanking OFF failed");
        } else {
            // 每次从断电唤醒后，重新强制全屏脏化重绘，防止醒来时局部黑屏
            lv_obj_invalidate(lv_scr_act());
        }
    }

    return 0;
}
