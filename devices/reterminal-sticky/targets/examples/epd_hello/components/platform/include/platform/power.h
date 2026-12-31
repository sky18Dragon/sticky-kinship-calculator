#pragma once

namespace platform {

// 等 OK 键松开后进入深睡，按 OK 键唤醒并重新启动。
// 调用前须保存数据，并用 display_sleep() 让面板休眠。
[[noreturn]] void power_sleep();

}  // namespace platform
