# RP2350 FreeRTOS LED Blink — Windows Setup Guide

A minimal FreeRTOS project for the **RP2350** (Raspberry Pi Pico 2) that blinks an LED on **GPIO 2**. Designed to work out of the box on **Windows** with the **Raspberry Pi Pico VS Code extension**.

---

## What's Included

```
RP2350-FreeRTOS-LED-Blink/
├── CMakeLists.txt                  # Build configuration
├── FreeRTOSConfig.h                # FreeRTOS kernel settings (see reference below)
├── FreeRTOS_Kernel_import.cmake    # Locates the correct RP2350 FreeRTOS port
├── pico_sdk_import.cmake           # Standard Pico SDK bootstrap
├── src/
│   └── main.c                      # LED blink task on GPIO 2
└── .vscode/
    ├── settings.json               # CMake + IntelliSense config
    ├── launch.json                 # Debug via Cortex-Debug + OpenOCD
    ├── tasks.json                  # Build, flash, and run tasks
    └── c_cpp_properties.json       # C/C++ extension config
```

---

## Prerequisites

1. **Visual Studio Code** — [https://code.visualstudio.com](https://code.visualstudio.com)
2. **Raspberry Pi Pico extension for VS Code** — Install from the VS Code Extensions Marketplace by searching for `Raspberry Pi Pico`. This extension automatically installs and manages:
   - Pico SDK (v2.2.0+)
   - ARM GCC Toolchain
   - CMake & Ninja
   - picotool
   - OpenOCD (for debugging)
3. **Git for Windows** — [https://git-scm.com/download/win](https://git-scm.com/download/win) (required for the extension to work properly)

> **You do not need to manually install CMake, Ninja, or the ARM toolchain.** The Pico extension handles everything.

---

## ⚠️ Important: Do NOT Use OneDrive or Cloud-Synced Folders

**Place this project on a local, non-synced path** such as:

```
C:\Dev\RP2350-FreeRTOS-LED-Blink\
```

or

```
C:\Users\YourName\RP2350-FreeRTOS-LED-Blink\
```

**Do NOT place the project on your Desktop or Documents folder if they are synced by OneDrive, Google Drive, Dropbox, or iCloud.** Cloud sync services lock files in the background, which causes CMake's download and build steps to fail with cryptic errors like `Failed to remove directory` or stalled FetchContent operations.

To check if your Desktop is synced: if the path contains `OneDrive` (e.g. `C:\Users\YourName\OneDrive\Desktop\`), it is synced and you should move the project elsewhere.

---

## Getting Started

### Step 1 — Extract the project

Extract the ZIP to a **local, non-cloud-synced folder**:

```
C:\Dev\RP2350-FreeRTOS-LED-Blink\
```

### Step 2 — Open in VS Code

Open VS Code, then use **File → Open Folder** and select the `RP2350-FreeRTOS-LED-Blink` folder.

The Pico extension should detect the project automatically. If prompted to configure the project, click **Yes**.

### Step 3 — Wait for CMake to configure

On the first run, CMake will:
1. Detect the Pico SDK (provided by the extension at `~/.pico-sdk/sdk/`)
2. Download the FreeRTOS Kernel V11.2.0 (ZIP, ~2 MB)
3. Download the FreeRTOS Community-Supported-Ports (ZIP, ~200 KB) — this contains the RP2350 ARM port
4. Configure the build system

This takes about **30–60 seconds** on the first run. Subsequent builds are fast because the downloads are cached in the `build/` folder.

If the configure fails, delete the `build/` folder and try again (**View → Command Palette → CMake: Delete Cache and Reconfigure**).

### Step 4 — Build

Click the **Build** button in the bottom status bar, or press `Ctrl+Shift+B` and select **Compile Project**.

The output `.uf2` file will be at:

```
build/led-blink-freertos.uf2
```

### Step 5 — Flash to the board

**Option A — Drag and Drop (no debug probe needed):**

1. Hold the **BOOTSEL** button on your Pico 2 board
2. Connect it to your PC via USB (while still holding BOOTSEL)
3. Release BOOTSEL — a drive called **RP2350** will appear in File Explorer
4. Drag `build/led-blink-freertos.uf2` onto that drive
5. The board will reboot and the LED on GPIO 2 should start blinking

**Option B — picotool (via VS Code task):**

Use the **Run Project** task in VS Code (Terminal → Run Task → Run Project). This uses `picotool` to flash over USB without needing BOOTSEL mode (requires the board to already be running a Pico SDK application).

### Step 6 — Serial Monitor (optional)

Since USB serial is enabled (`pico_enable_stdio_usb`), you can open a serial monitor to see `printf` output. Use any serial terminal (PuTTY, the VS Code Serial Monitor extension, etc.) at **115200 baud** on the COM port that appears when the Pico is connected.

---

## Hardware Wiring

The default code blinks an LED on **GPIO 2**. Connect your LED as follows:

```
GPIO 2 ──── 330Ω Resistor ──── LED (Anode +) ──── LED (Cathode -) ──── GND
```

To change the pin, edit the `LED_PIN` define in `src/main.c`:

```c
#define LED_PIN 2   // Change this to your desired GPIO number
```

---

## Project Structure Explained

| File | Purpose |
|---|---|
| `CMakeLists.txt` | Main build file. Defines the project, links Pico SDK and FreeRTOS libraries, and auto-downloads FreeRTOS if not present locally. |
| `FreeRTOSConfig.h` | FreeRTOS kernel configuration. Controls scheduler behavior, memory, SMP, timers, and more. See the full reference below. |
| `FreeRTOS_Kernel_import.cmake` | Locates the correct FreeRTOS port for RP2350 (ARM Cortex-M33 Non-TrustZone). |
| `pico_sdk_import.cmake` | Standard Pico SDK bootstrap file. The extension sets `PICO_SDK_PATH` automatically. |
| `src/main.c` | Application entry point. Creates a FreeRTOS task that toggles GPIO 2 every 500 ms. |

---

## Adding Your Own Tasks

To add more tasks, follow the pattern in `main.c`:

```c
// 1. Define your task function
static void myTask(void *pvParameters) {
    while (true) {
        // Your code here
        vTaskDelay(pdMS_TO_TICKS(100));  // Delay 100ms
    }
}

// 2. Create it in main(), before vTaskStartScheduler()
xTaskCreate(
    myTask,                 // Function
    "My_Task",              // Name (max 16 chars, for debugging)
    1024,                   // Stack size in words (4096 bytes on RP2350)
    NULL,                   // Parameter passed to the task
    tskIDLE_PRIORITY + 1,   // Priority (higher number = higher priority)
    NULL                    // Task handle (optional, for later control)
);
```

---

## Adding Pico SDK Libraries

To use more hardware features, add the corresponding library to `CMakeLists.txt` in the `target_link_libraries` section:

```cmake
target_link_libraries(${TARGET_NAME} PRIVATE
    pico_stdlib
    hardware_gpio
    hardware_adc          # Analog-to-digital converter
    hardware_i2c          # I2C bus
    hardware_spi          # SPI bus
    hardware_pwm          # PWM output
    hardware_uart         # UART serial
    hardware_timer        # Hardware timers
    pico_multicore        # Dual-core support

    freertos_config
    FreeRTOS-Kernel
    FreeRTOS-Kernel-Heap3
)
```

---

## FreeRTOSConfig.h — Configuration Reference

All FreeRTOS kernel behavior is controlled through `FreeRTOSConfig.h` in the project root. Below is a breakdown of every setting and what it does.

### Scheduler Settings

| Setting | Default | Description |
|---|---|---|
| `configUSE_PREEMPTION` | `1` | **1** = preemptive scheduling (higher-priority tasks interrupt lower-priority ones). **0** = cooperative (tasks must explicitly yield). Leave at 1 for most projects. |
| `configUSE_TICKLESS_IDLE` | `0` | **1** = the scheduler stops the tick interrupt during idle to save power. Useful for battery-powered projects. **0** = tick always runs. |
| `configUSE_IDLE_HOOK` | `0` | **1** = call your `vApplicationIdleHook()` function every idle cycle. Useful for putting the chip into low-power mode or running background work. You must implement the function if enabled. |
| `configUSE_TICK_HOOK` | `0` | **1** = call your `vApplicationTickHook()` function every tick interrupt. Useful for periodic polling. You must implement the function if enabled. |
| `configTICK_RATE_HZ` | `1000` | Number of scheduler ticks per second. **1000** = 1 ms tick resolution. Lower values (e.g. 100) reduce overhead but make `vTaskDelay` less precise. |
| `configMAX_PRIORITIES` | `16` | Maximum number of priority levels (0 to 15). Higher values use slightly more RAM. Most projects need 4–8. |
| `configMINIMAL_STACK_SIZE` | `256` | Minimum stack size (in words, not bytes) for the idle task and any task created with this size. On RP2350, 256 words = 1024 bytes. |
| `configUSE_16_BIT_TICKS` | `0` | **0** = 32-bit tick counter (overflows after ~49 days at 1000 Hz). **1** = 16-bit (overflows after ~65 seconds). Always use 0 on 32-bit MCUs. |
| `configIDLE_SHOULD_YIELD` | `1` | **1** = the idle task yields immediately if another task at idle priority is ready. **0** = idle task takes its full time slice. |
| `configUSE_TIME_SLICING` | `1` | **1** = tasks at the same priority take turns in round-robin fashion. **0** = a task runs until it blocks or a higher-priority task preempts it. |

### Memory Settings

| Setting | Default | Description |
|---|---|---|
| `configSUPPORT_STATIC_ALLOCATION` | `0` | **1** = allow creating tasks, queues, etc. with statically allocated memory (you provide the buffer). **0** = dynamic only. |
| `configSUPPORT_DYNAMIC_ALLOCATION` | `1` | **1** = allow `xTaskCreate`, `xQueueCreate`, etc. that allocate memory from the FreeRTOS heap. |
| `configTOTAL_HEAP_SIZE` | `128*1024` | Size of the FreeRTOS heap in bytes (128 KB). The RP2350 has 520 KB of SRAM, so you can increase this if needed. Only used with heap_1, heap_2, heap_4, or heap_5 (this project uses heap_3, which wraps the standard `malloc`). |
| `configAPPLICATION_ALLOCATED_HEAP` | `0` | **1** = you provide the heap array (`uint8_t ucHeap[]`) instead of FreeRTOS defining it. Useful for placing the heap in a specific memory region. |

> **Note on heap_3:** This project links `FreeRTOS-Kernel-Heap3`, which uses the standard C library `malloc()` and `free()`. This means `configTOTAL_HEAP_SIZE` is **not used** — the system heap size is determined by the linker script instead. To use a FreeRTOS-managed heap (where `configTOTAL_HEAP_SIZE` matters), change `FreeRTOS-Kernel-Heap3` to `FreeRTOS-Kernel-Heap4` in `CMakeLists.txt`.

### Hook Functions (Error Handling)

| Setting | Default | Description |
|---|---|---|
| `configCHECK_FOR_STACK_OVERFLOW` | `1` | **0** = disabled. **1** = check on task switch (fast, catches most overflows). **2** = also fills the stack with a known pattern and verifies it (slower but more thorough). When a stack overflow is detected, `vApplicationStackOverflowHook()` is called. |
| `configUSE_MALLOC_FAILED_HOOK` | `1` | **1** = call `vApplicationMallocFailedHook()` when a FreeRTOS memory allocation fails. Useful for catching out-of-memory conditions during development. |
| `configUSE_DAEMON_TASK_STARTUP_HOOK` | `0` | **1** = call `vApplicationDaemonTaskStartupHook()` once when the timer daemon task first starts. Useful for one-time initialization that requires the scheduler to be running. |

### Synchronization Primitives

| Setting | Default | Description |
|---|---|---|
| `configUSE_MUTEXES` | `1` | Enable mutex support (mutual exclusion locks with priority inheritance). |
| `configUSE_RECURSIVE_MUTEXES` | `1` | Enable recursive mutexes (a task can take the same mutex multiple times without deadlocking). |
| `configUSE_COUNTING_SEMAPHORES` | `1` | Enable counting semaphores (semaphores that can be given multiple times). |
| `configUSE_QUEUE_SETS` | `1` | Enable queue sets (block on multiple queues/semaphores simultaneously). |
| `configQUEUE_REGISTRY_SIZE` | `8` | Max number of queues/semaphores that can be registered with a name for kernel-aware debugger support. Set to 0 to save RAM if not debugging. |

### Software Timers

| Setting | Default | Description |
|---|---|---|
| `configUSE_TIMERS` | `1` | **1** = enable software timers. Creates a background "timer daemon" task. |
| `configTIMER_TASK_PRIORITY` | `15` (MAX-1) | Priority of the timer daemon task. Set high so timer callbacks run promptly. |
| `configTIMER_QUEUE_LENGTH` | `10` | Number of pending timer commands the queue can hold. Increase if you use many timers. |
| `configTIMER_TASK_STACK_DEPTH` | `1024` | Stack size (in words) for the timer daemon task. Increase if your timer callbacks do heavy work or use `printf`. |

### SMP (Dual-Core) Settings

The RP2350 has two Cortex-M33 cores. These settings control how FreeRTOS uses them.

| Setting | Default | Description |
|---|---|---|
| `configNUMBER_OF_CORES` | `2` | Number of cores FreeRTOS should use. Set to **1** to run FreeRTOS on a single core only (the second core is then free for your own bare-metal code via `pico_multicore`). |
| `configUSE_CORE_AFFINITY` | `1` | **1** = you can pin tasks to a specific core using `vTaskCoreAffinitySet()`. **0** = tasks can run on any core. Only available when `configNUMBER_OF_CORES > 1`. |
| `configRUN_MULTIPLE_PRIORITIES` | `1` | **1** = both cores can run tasks of different priorities simultaneously. **0** = only the highest-priority ready tasks run (less parallelism but simpler). |
| `configTICK_CORE` | `0` | Which core handles the tick interrupt (0 or 1). |
| `configUSE_TASK_PREEMPTION_DISABLE` | `0` | **1** = tasks can temporarily disable being preempted using `vTaskPreemptionDisable()`. Useful for critical sections that shouldn't be interrupted by other tasks. |

### RP2350-Specific Settings

| Setting | Default | Description |
|---|---|---|
| `configSUPPORT_PICO_SYNC_INTEROP` | `1` | Allow FreeRTOS to interoperate with the Pico SDK's `mutex` and `critical_section` primitives. Leave at 1. |
| `configSUPPORT_PICO_TIME_INTEROP` | `1` | Allow FreeRTOS to interoperate with the Pico SDK's `sleep_ms()` / `sleep_until()`. Leave at 1. |
| `configENABLE_MPU` | `0` | **1** = enable the Memory Protection Unit for task isolation. Advanced feature — requires MPU-compatible port and careful memory region setup. |
| `configENABLE_FPU` | `1` | **1** = save/restore floating-point registers on context switch. Disable if no task uses `float`/`double` to save a small amount of context-switch time. |
| `configMAX_SYSCALL_INTERRUPT_PRIORITY` | `16` | Interrupts at or above this priority can use FreeRTOS API calls (like `xSemaphoreGiveFromISR`). Interrupts above this priority are "interrupt-safe" but cannot call FreeRTOS APIs. Lower number = higher priority on ARM. |

### Debug & Statistics

| Setting | Default | Description |
|---|---|---|
| `configGENERATE_RUN_TIME_STATS` | `0` | **1** = track how much CPU time each task uses. Requires you to provide a high-resolution timer via `portCONFIGURE_TIMER_FOR_RUN_TIME_STATS()` and `portGET_RUN_TIME_COUNTER_VALUE()`. |
| `configUSE_TRACE_FACILITY` | `0` | **1** = enable `uxTaskGetSystemState()` and task trace features. Required for tools like Tracealyzer. |
| `configUSE_STATS_FORMATTING_FUNCTIONS` | `0` | **1** = enable `vTaskList()` and `vTaskGetRunTimeStats()` which return human-readable task info strings. Requires `configUSE_TRACE_FACILITY` to also be 1. |
| `configASSERT(x)` | `assert(x)` | Called when a FreeRTOS internal assertion fails. In debug builds, this halts the CPU with a panic. You can redefine this to log the error, blink an LED, etc. |

### Optional API Functions

These `INCLUDE_*` defines control which FreeRTOS API functions are compiled in. Set to **0** to exclude functions you don't use, saving a small amount of flash:

| Setting | Default | What It Enables |
|---|---|---|
| `INCLUDE_vTaskPrioritySet` | `1` | `vTaskPrioritySet()` — change a task's priority at runtime |
| `INCLUDE_uxTaskPriorityGet` | `1` | `uxTaskPriorityGet()` — read a task's current priority |
| `INCLUDE_vTaskDelete` | `1` | `vTaskDelete()` — delete a task |
| `INCLUDE_vTaskSuspend` | `1` | `vTaskSuspend()` / `vTaskResume()` — suspend and resume tasks |
| `INCLUDE_vTaskDelayUntil` | `1` | `vTaskDelayUntil()` — delay until an absolute tick count (precise periodic timing) |
| `INCLUDE_vTaskDelay` | `1` | `vTaskDelay()` — delay for a number of ticks |
| `INCLUDE_xTaskGetSchedulerState` | `1` | `xTaskGetSchedulerState()` — check if the scheduler is running |
| `INCLUDE_xTaskGetCurrentTaskHandle` | `1` | `xTaskGetCurrentTaskHandle()` — get the handle of the currently running task |
| `INCLUDE_uxTaskGetStackHighWaterMark` | `1` | `uxTaskGetStackHighWaterMark()` — check how much stack space a task has remaining |
| `INCLUDE_xTaskGetIdleTaskHandle` | `1` | `xTaskGetIdleTaskHandle()` — get the idle task's handle |
| `INCLUDE_eTaskGetState` | `1` | `eTaskGetState()` — get a task's current state (running, blocked, etc.) |
| `INCLUDE_xTimerPendFunctionCall` | `1` | `xTimerPendFunctionCall()` — run a function in the timer daemon context |
| `INCLUDE_xTaskAbortDelay` | `1` | `xTaskAbortDelay()` — unblock a task that is in a delayed state |
| `INCLUDE_xTaskGetHandle` | `1` | `xTaskGetHandle()` — get a task handle by its name |
| `INCLUDE_xTaskResumeFromISR` | `1` | `xTaskResumeFromISR()` — resume a task from an interrupt |
| `INCLUDE_xQueueGetMutexHolder` | `1` | `xQueueGetMutexHolder()` — check which task holds a mutex |

---

## Common Recipes

### Change the blink speed

In `src/main.c`, change the `500` in `vTaskDelay(pdMS_TO_TICKS(500))` to your desired period in milliseconds.

### Use only one core

In `FreeRTOSConfig.h`, change:

```c
#define configNUMBER_OF_CORES   1
#define configUSE_CORE_AFFINITY 0
```

### Enable run-time statistics

In `FreeRTOSConfig.h`:

```c
#define configGENERATE_RUN_TIME_STATS       1
#define configUSE_TRACE_FACILITY            1
#define configUSE_STATS_FORMATTING_FUNCTIONS 1
```

You will also need to provide a timer — see the [FreeRTOS docs on run-time stats](https://www.freertos.org/rtos-run-time-stats.html).

### Switch to FreeRTOS-managed heap (heap_4)

In `CMakeLists.txt`, change:

```cmake
FreeRTOS-Kernel-Heap3    # Uses standard malloc()
```

to:

```cmake
FreeRTOS-Kernel-Heap4    # FreeRTOS-managed heap with coalescence
```

Then `configTOTAL_HEAP_SIZE` in `FreeRTOSConfig.h` will control the heap size.

### Use a different board

In `CMakeLists.txt`, change the default board:

```cmake
set(PICO_BOARD pico2)       # Standard Pico 2 (RP2350)
# set(PICO_BOARD pico2_w)   # Pico 2 W (RP2350 + WiFi) — also add pico_cyw43_arch_none to libraries
```

---

## Troubleshooting

| Problem | Solution |
|---|---|
| CMake configure fails or hangs | Delete the entire `build/` folder and reconfigure. Make sure the project is NOT on OneDrive/cloud-synced folders. |
| `FreeRTOS not found` error | Ensure you have an internet connection on the first build — CMake needs to download FreeRTOS. After the first successful configure, builds work offline. |
| IntelliSense shows red squiggles | Wait for CMake to finish configuring. If squiggles persist, run **CMake: Delete Cache and Reconfigure** from the Command Palette. |
| Cannot find `config_autogen.h` | This file is generated during CMake configure. Delete `build/` and reconfigure. |
| Flashing via picotool fails | Make sure the board is connected via USB and running a Pico SDK application (or is in BOOTSEL mode). |
| LED doesn't blink | Verify your LED is wired to GPIO 2 with a current-limiting resistor, and the polarity is correct (long leg = anode = GPIO pin side). |

---

## License

This project template is based on the [RP2350-FreeRTOS-Template-Multiplatform](https://github.com/MikeeMC/RP2350-FreeRTOS-Template-Multiplatform) and is provided under the MIT License. FreeRTOS is provided under the MIT License by Amazon.com, Inc.