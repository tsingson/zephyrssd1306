#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/display/cfb.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

int main(void)
{
    const struct device *dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
    if (!device_is_ready(dev)) return -ENODEV;

    if (display_set_pixel_format(dev, PIXEL_FORMAT_MONO10) != 0) {
        if (display_set_pixel_format(dev, PIXEL_FORMAT_MONO01) != 0) return -EIO;
    }
    if (cfb_framebuffer_init(dev) != 0) return -EIO;

    cfb_framebuffer_clear(dev, true);
    if (cfb_framebuffer_set_font(dev, 0) != 0) return -EIO;
    if (cfb_print(dev, "Hello", 0, 0) != 0) return -EIO;
    if (cfb_framebuffer_finalize(dev) != 0) return -EIO;

    display_blanking_off(dev);   // 关键

    // 3. 选择字体（0号通常为默认内置小字体）
    cfb_framebuffer_set_font(dev, 0);

    // 4. 打印文本 "Hello, Gemini" 到坐标 (0, 0)
    cfb_print(dev, "Hello, Gemini", 0, 0);
    // 刷新缓冲区到屏幕
    cfb_framebuffer_finalize(dev);
    LOG_INF("Display content shown successfully.");

    while (1) {
        // 保持点亮 5 秒
        k_msleep(500);
        cfb_print(dev, "Hello, Gemini", 0, 0);
        // 刷新缓冲区到屏幕
        cfb_framebuffer_finalize(dev);
        // 5. 进入低功耗断电休眠模式 (开启 Blanking)
        // 该操作会向 SSD1306 发送 0xAE 指令（Display OFF），关闭内部电荷泵，进入深度休眠
        LOG_INF("Entering sleep mode (Display OFF)...");
        // if (display_blanking_on(dev) != 0) {
        //     LOG_WRN("Failed to enter sleep mode");
        // }

        // 休眠 5 秒
        // k_msleep(5000);

        // 6. 唤醒屏幕 (关闭 Blanking)
        // 该操作会向 SSD1306 发送 0xAF 指令（Display ON），重新激活屏幕
        LOG_INF("Waking up display (Display ON)...");
        // if (display_blanking_off(dev) != 0) {
        //     LOG_WRN("Failed to wake up display");
        // }
    }

    return 0;
}
