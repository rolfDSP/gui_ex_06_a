# removeableDev library

**Version:** 1.0.0 &nbsp;·&nbsp; **Language:** C++20 &nbsp;·&nbsp; **Type:** static library
**Platforms:** Linux (Ubuntu) and Windows 11 (native build or MinGW-w64 cross-compile from Linux/WSL)

`removeableDev` detects when a removable storage device (a USB stick, a USB hard
disk or SSD, or an SD card) is plugged in or removed, and tells you the folder it
is mounted on. On Linux that is a path such as `/media/rolf/SDCARD`, and on
Windows a drive root such as `E:\`.

A background worker thread checks the system every 2 seconds and reports every
change through a callback, which you can use to update the GUI.

---

## Contents

1. [Features](#1-features)
2. [Folder structure](#2-folder-structure)
3. [Building](#3-building)
4. [Quick start](#4-quick-start)
5. [API reference](#5-api-reference)
6. [Examples](#6-examples)
7. [How it works](#7-how-it-works)
8. [Thread safety](#8-thread-safety)
9. [Limitations and known behaviour](#9-limitations-and-known-behaviour)
10. [Troubleshooting](#10-troubleshooting)
11. [Extending the library](#11-extending-the-library)

---

## 1. Features

- Detects **added** and **removed** removable devices while the program runs.
- Returns the **mount path** (folder or drive root), the **device name** and the
  **volume label**.
- Recognises USB devices that the operating system calls "fixed", such as
  external USB hard disks. Windows reports these as `DRIVE_FIXED`, and Linux
  marks them as non-removable.
- On Windows, empty SD card readers are ignored and do not show a
  "There is no disk in the drive" message box.
- Needs no administrator or root rights.
- The worker thread starts with `start()` and ends with `stop()` or when the
  object is destroyed. `stop()` returns immediately and does not wait for the
  2-second interval to run out.
- The only dependencies are the C++ standard library plus the operating system
  API (Win32 on Windows, `/proc` and `/sys` on Linux).

---

## 2. Folder structure

```
libs/removeableDev/
├── CMakeLists.txt              build script (static library)
├── CMakePresets.json           presets for building the library on its own
├── public/                     everything a user of the library needs
│   ├── inc/
│   │   └── removeableDev.hpp   the public header: DeviceInfo, RemoveableDev
│   └── doc/
│       └── README.md           this document
├── private/                    implementation, not needed by users
│   └── src/
│       ├── removeableDev.cpp           thread, change detection, callback
│       ├── scanDevices_linux.cpp       device scan for Linux
│       └── scanDevices_windows.cpp     device scan for Windows
├── lib/                        build output (created by the build)
│   ├── linux/   libremoveableDev.a   libremoveableDevd.a
│   └── windows/ libremoveableDev.a   libremoveableDevd.a
└── build/                      CMake build folders (one per preset)
```

Debug builds get a `d` suffix (`libremoveableDevd.a`), so the Debug and Release
libraries can sit in the same folder.

CMake compiles only one of the two `scanDevices_*.cpp` files, the one for the
platform being built. Both files implement the same function,
`RemoveableDev::scanDevices()`.

---

## 3. Building

### 3.1 As part of the main project (normal case)

The top-level `CMakeLists.txt` already contains:

```cmake
add_subdirectory(libs/removeableDev)
target_link_libraries(gui_ex_06_a PRIVATE removeableDev)
```

Linking the `removeableDev` target automatically adds:

- the include path `libs/removeableDev/public/inc`, so `#include "removeableDev.hpp"` works
- C++20
- the thread library (`pthread` on Linux, `winpthread` on MinGW)

Build the main project as usual:

```bash
cmake --preset linux-release   && cmake --build --preset linux-release
cmake --preset windows-release && cmake --build --preset windows-release
```

### 3.2 The library on its own

Run these from `libs/removeableDev`:

| Preset            | Platform                         | Output                                |
|-------------------|----------------------------------|---------------------------------------|
| `linux-debug`     | Linux                            | `lib/linux/libremoveableDevd.a`       |
| `linux-release`   | Linux                            | `lib/linux/libremoveableDev.a`        |
| `windows-debug`   | Windows (MinGW-w64 cross-build)  | `lib/windows/libremoveableDevd.a`     |
| `windows-release` | Windows (MinGW-w64 cross-build)  | `lib/windows/libremoveableDev.a`      |

```bash
cd libs/removeableDev
cmake --preset linux-release
cmake --build --preset linux-release
```

The Windows presets use the toolchain file `../../cmake/mingw-w64-x86_64.cmake`.
It selects the `posix` thread variant of MinGW (`x86_64-w64-mingw32-g++-posix`),
which `std::thread` requires. To install it: `sudo apt install mingw-w64`.

### 3.3 Using the prebuilt `.a` without CMake

```bash
# Linux
g++ -std=c++20 -I libs/removeableDev/public/inc main.cpp \
    libs/removeableDev/lib/linux/libremoveableDev.a -pthread

# Windows (MinGW cross-compile)
x86_64-w64-mingw32-g++-posix -std=c++20 -I libs/removeableDev/public/inc main.cpp \
    libs/removeableDev/lib/windows/libremoveableDev.a -static
```

---

## 4. Quick start

```cpp
#include "removeableDev.hpp"
#include <iostream>

int main()
{
    RemoveableDev dev;

    dev.setCallback([](const DeviceInfo& d, bool added) {
        std::cout << (added ? "plugged in: " : "removed:    ")
                  << d.mountPath << std::endl;
    });

    dev.start();          // worker thread now checks every 2 seconds
    std::cin.get();       // ... plug devices in and out, press Enter to quit
    dev.stop();           // optional, the destructor calls it too
}
```

Output on Windows with an external USB disk connected:

```
Device added:   D: -> D:\  [My Passport]
plugged in: D:\
```

The `Device added:` line comes from the library itself (see
[section 7.3](#73-change-detection--checkdevices)). The `plugged in:` line comes
from the callback.

---

## 5. API reference

Everything is declared in `public/inc/removeableDev.hpp`.

### 5.1 `struct DeviceInfo`

Describes one mounted removable device.

| Member      | Type          | Linux example          | Windows example  | Meaning                                  |
|-------------|---------------|------------------------|------------------|------------------------------------------|
| `mountPath` | `std::string` | `/media/rolf/SDCARD`   | `E:\`            | Folder where the files of the device are |
| `device`    | `std::string` | `/dev/sdb1`            | `E:`             | Operating system name of the device      |
| `label`     | `std::string` | `SDCARD`               | `My Passport`    | Volume label (may be empty)              |

All strings are **UTF-8**. On Windows the wide-character (UTF-16) names are
converted, so labels with umlauts such as `Fotos März` come out correctly.

A device is identified by `mountPath` together with `device`. If the same stick
is unplugged and plugged in again, it is reported as "removed" and then "added".

### 5.2 `class RemoveableDev`

#### Construction and destruction

```cpp
RemoveableDev();
~RemoveableDev();
```

- The constructor does **not** start the thread.
- The destructor calls `stop()`, so destroying the object always ends the
  thread cleanly.
- The class **cannot be copied**: its copy constructor and copy assignment are
  deleted, because a copy would share the running thread. Use a pointer or
  `std::unique_ptr` if the object has to be passed around.

#### `void start()`

Starts the worker thread. The first check runs immediately, and after that one
check runs every 2 seconds.

- Calling `start()` while the thread is already running does nothing.
- Calling it after `stop()` starts a new thread. The list of known devices from
  the previous run is kept, so only real changes are reported.

#### `void stop()`

Tells the worker thread to finish and **waits** until it has ended. The thread
is woken immediately, so `stop()` returns within milliseconds, or at most after
the device check that is running at that moment. Calling it when no thread is
running does nothing.

> Do **not** call `stop()` from inside the callback. The callback runs in the
> worker thread, so the thread would wait for itself. This is a deadlock, and
> `std::thread::join` throws an exception.

#### `bool isRunning() const`

Returns `true` from `start()` until `stop()`.

#### `std::string getVersion() const`

Returns the library version as text, currently `"V 1.0.0"`.

#### `void setCallback(DeviceCallback cb)`

```cpp
using DeviceCallback = std::function<void(const DeviceInfo& dev, bool added)>;
```

Registers the function that is called for each change:

- `added == true`: `dev` was plugged in, or was already connected at the first check
- `added == false`: `dev` was removed (`dev` holds its last known data)

You can call `setCallback()` before or after `start()`, and pass `nullptr` to
remove the callback. **The callback runs in the worker thread**, see
[section 8](#8-thread-safety).

#### `std::vector<DeviceInfo> getDevices() const`

Returns a **copy** of the device list from the most recent check. The list is
empty until the thread has completed its first check.

#### `static std::vector<DeviceInfo> scanDevices()`

Checks the system **right now** and returns all mounted removable devices. You
can call it at any time without creating an object or starting the thread. The
worker thread uses this function internally.

---

## 6. Examples

### 6.1 One-off scan without the thread

```cpp
#include "removeableDev.hpp"
#include <iostream>

int main()
{
    const auto devices = RemoveableDev::scanDevices();

    std::cout << devices.size() << " removable device(s)\n";
    for (const auto& d : devices) {
        std::cout << "  " << d.device << " -> " << d.mountPath
                  << "  [" << d.label << "]\n";
    }
}
```

```
1 removable device(s)
  D: -> D:\  [My Passport]
```

### 6.2 Using it in the wxWidgets GUI (MainFrame)

wxWidgets windows must only be changed from the **GUI thread**. The callback
runs in the worker thread, so `CallAfter()` passes the event on to the GUI
thread:

```cpp
// MainFrame.h
#include <memory>
#include "removeableDev.hpp"

class MainFrame : public wxFrame
{
    // ...
private:
    void onDeviceChanged(const DeviceInfo& dev, bool added);

    std::unique_ptr<RemoveableDev> m_dev;   // no manual delete needed
};
```

```cpp
// MainFrame.cpp
MainFrame::MainFrame() : wxFrame(nullptr, wxID_ANY, "Demo")
{
    // ...
    m_dev = std::make_unique<RemoveableDev>();

    m_dev->setCallback([this](const DeviceInfo& dev, bool added) {
        // worker thread: no GUI calls here, only pass the event on
        CallAfter([this, dev, added] { onDeviceChanged(dev, added); });
    });
    m_dev->start();
}

MainFrame::~MainFrame()
{
    // stop the thread FIRST, so no CallAfter() can reach a half-destroyed frame
    m_dev.reset();
}

void MainFrame::onDeviceChanged(const DeviceInfo& dev, bool added)
{
    // GUI thread: windows may be changed here
    if (added) {
        SetStatusText("Device added: " + wxString::FromUTF8(dev.mountPath));
    } else {
        SetStatusText("Device removed: " + wxString::FromUTF8(dev.mountPath));
    }
}
```

Notes:

- Use `wxString::FromUTF8()`, because the library returns UTF-8.
- `CallAfter()` is safe to call from any thread. It places the call in the
  event queue of the GUI thread.
- `SetStatusText` requires a status bar (`CreateStatusBar()`).

### 6.3 Listing the files of a newly added device

```cpp
#include "removeableDev.hpp"
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

int main()
{
    RemoveableDev dev;
    dev.setCallback([](const DeviceInfo& d, bool added) {
        if (!added) return;

        // mountPath is UTF-8: build the path from char8_t, so that umlauts
        // are also correct on Windows (C++20, replaces the deprecated fs::u8path)
        const fs::path root(std::u8string(d.mountPath.begin(), d.mountPath.end()));

        std::error_code ec;
        for (const auto& entry : fs::directory_iterator(root, ec)) {
            std::cout << "  " << entry.path().filename().string() << '\n';
        }
        if (ec) std::cout << "  cannot read: " << ec.message() << '\n';
    });

    dev.start();
    std::cin.get();
}
```

The callback blocks the worker thread while it runs. Short jobs like listing a
folder are fine, but long jobs such as copying gigabytes should run in their
own thread, or the next device checks are delayed.

### 6.4 Asking for the current state at any time

```cpp
for (const auto& d : m_dev->getDevices()) {
    std::cout << d.mountPath << '\n';
}
```

`getDevices()` returns the result of the most recent check, which is at most
2 seconds old. When the state has to be current to the moment, call
`RemoveableDev::scanDevices()` instead.

### 6.5 Only reacting to SD cards or a specific label

```cpp
dev.setCallback([](const DeviceInfo& d, bool added) {
    if (added && d.label == "BACKUP") {
        std::cout << "Backup disk connected at " << d.mountPath << '\n';
    }
#ifdef __linux__
    if (added && d.device.rfind("/dev/mmcblk", 0) == 0) {
        std::cout << "SD card in the built-in slot: " << d.mountPath << '\n';
    }
#endif
});
```

---

## 7. How it works

### 7.1 Overview

```
 GUI / main thread                         worker thread (thrdFn)
 ─────────────────                         ──────────────────────
 dev.start() ───── creates ──────────────►  loop while m_bRunning:
                                              │
                                              ├─ checkDevices()
                                              │    ├─ scanDevices()  ── Linux:   /proc/self/mounts + /sys
                                              │    │                 └─ Windows: drive letters + Win32 API
                                              │    ├─ compare with previous list
                                              │    └─ for each change: print + callback(dev, added)
                                              │
                                              └─ wait 2 s on condition variable
                                                 (or until stop() wakes it)
 dev.stop() ──── m_bRunning = false ─────►  loop ends
            ──── notify_all() ──────────►  wakes up immediately
            ──── join() ◄──────────────────  thread finished
```

The library **polls**: it checks the current state every 2 seconds. It does not
listen for operating-system events. Polling was chosen because:

- the same simple code structure works on Linux and Windows
- it needs no hidden window (Windows `WM_DEVICECHANGE`) and no extra library
  (Linux `libudev`)
- it reports the state **after mounting**, which is when the files can be
  used. A plain "USB device connected" event arrives before the drive is ready.

The cost is small: one check reads one small text file on Linux, or makes a few
API calls on Windows.

### 7.2 Thread lifecycle (`start`, `stop`, `thrdFn`)

Members involved:

| Member         | Type                      | Purpose                                         |
|----------------|---------------------------|-------------------------------------------------|
| `m_thread`     | `std::thread`             | the worker thread                               |
| `m_bRunning`   | `std::atomic<bool>`       | "keep running" flag, read by both threads      |
| `m_mtx`        | `std::mutex`              | used with the condition variable               |
| `m_cv`         | `std::condition_variable` | lets `stop()` interrupt the 2-second wait      |

**`start()`** sets `m_bRunning = true` and creates the thread with
`std::thread(&RemoveableDev::thrdFn, this)`. If `m_thread.joinable()` is true,
the thread already exists and nothing happens.

**`thrdFn()`** runs the loop:

```cpp
std::unique_lock<std::mutex> lock(m_mtx);
while (m_bRunning) {
    lock.unlock();
    checkDevices();                       // work runs WITHOUT the lock
    lock.lock();
    m_cv.wait_for(lock, 2000ms, [this] { return !m_bRunning; });
}
```

`wait_for` sleeps for at most 2 seconds. The predicate `!m_bRunning` makes it
return early when `stop()` has cleared the flag. It also protects against
*spurious wake-ups*, where a condition variable wakes up without having been
notified.

**`stop()`** clears the flag **while holding the mutex**, then calls
`notify_all()` and `join()`. Clearing the flag under the mutex matters. Without
it, `stop()` could clear the flag and notify in the short moment after the
worker has checked the predicate but before it has started waiting. The
notification would then be lost, and `stop()` would block for up to 2 seconds.

**The destructor** calls `stop()`. A `std::thread` that is destroyed while it
is still joinable calls `std::terminate()` and kills the program, so this call
is required.

### 7.3 Change detection (`checkDevices`)

```
current  = scanDevices()                          e.g. { D: }
previous = m_devices                              e.g. { E: }

added    = in current  but not in previous       { D: }
removed  = in previous but not in current        { E: }

m_devices = current
```

Two devices count as the same when both `mountPath` and `device` match.

The comparison and the update of `m_devices` happen under `m_devMtx`, and a
copy of the callback is taken at the same time. The lock is then **released**,
and only after that are the lines printed and the callback called. As a result:

- the callback can safely call `getDevices()` without deadlocking
- `setCallback()` from another thread never has to wait for a slow callback

Removals are reported before additions. When a stick is swapped quickly and
gets the same drive letter again, you therefore always see "removed" before
"added".

At the very first check `m_devices` is empty, so every device that is already
connected is reported as **added**. Your program does not need separate code
for devices that were plugged in before it started.

Each change is also printed to `std::cout`, for example
`Device added:   D: -> D:\  [My Passport]`. On Windows you only see this output
when the program is built as a console program (see
[section 10](#10-troubleshooting)).

### 7.4 Linux detection (`scanDevices_linux.cpp`)

**Step 1: read the mount table.** `/proc/self/mounts` lists every mounted file
system, one per line:

```
/dev/sdb1 /media/rolf/SD\040CARD vfat rw,nosuid,nodev,... 0 0
│         │
device    mount point (spaces are written as \040)
```

Lines whose device does not start with `/dev/` are skipped, which removes
`proc`, `tmpfs`, `sysfs` and similar. Octal escapes such as `\040` (space),
`\011` (tab), `\012` (newline) and `\134` (backslash) are converted back to the
real characters by `unescapeMountField()`.

**Step 2: decide whether the device is removable.** `isRemovableBlockDevice()`
works through sysfs:

```
/dev/sdb1
   │  fs::canonical()  (resolves symlinks such as /dev/disk/by-uuid/...)
   ▼
/sys/class/block/sdb1
   │  fs::canonical()
   ▼
/sys/devices/pci0000:00/0000:00:14.0/usb2/2-1/2-1:1.0/host6/.../block/sdb/sdb1
   │  a "partition" file exists → go up one level to the whole disk
   ▼
/sys/devices/pci0000:00/0000:00:14.0/usb2/2-1/2-1:1.0/host6/.../block/sdb
```

The disk counts as removable when **any** of the following is true:

| Check                                   | Catches                                              |
|-----------------------------------------|------------------------------------------------------|
| sysfs path contains `/usb`              | USB sticks, USB HDDs/SSDs, USB card readers          |
| sysfs path contains `/mmc`              | built-in SD card slots (`/dev/mmcblk0p1`)            |
| `<disk>/removable` contains `1`         | other drives the kernel marks as removable           |

The `removable` file alone would not be enough: most external USB **hard
disks** report `removable = 0`, because the medium cannot be taken out of the
drive. That is why the USB check comes first.

**Label:** Ubuntu's automounter (udisks2) names the mount folder after the
volume label, so the last part of the mount path is used as the label. For
`/media/rolf/SDCARD` that is `SDCARD`.

### 7.5 Windows detection (`scanDevices_windows.cpp`)

```
GetLogicalDrives()            bit mask of used drive letters A..Z
   │  for each letter
   ▼
GetDriveTypeW("X:\")
   ├─ DRIVE_REMOVABLE ─────────────────────────────┐   USB stick, SD card
   ├─ DRIVE_FIXED ── isUsbOrSdBus(X)? ── yes ──────┤   USB HDD / SSD
   │                                  └─ no → skip  │   (internal disk C:)
   └─ CD-ROM, network, RAM disk → skip              │
                                                    ▼
                         GetVolumeInformationW("X:\")
                            ├─ fails → skip (card reader without card)
                            └─ ok    → DeviceInfo { "X:\", "X:", label }
```

**`isUsbOrSdBus()`** opens the volume `\\.\X:` with **access rights 0**. This
only allows queries, so no administrator rights are needed. It then sends
`IOCTL_STORAGE_QUERY_PROPERTY` with `StorageDeviceProperty`. The answer, a
`STORAGE_DEVICE_DESCRIPTOR`, contains:

- `BusType`: how the disk is connected. The code accepts `BusTypeUsb`,
  `BusTypeSd` and `BusTypeMmc`.
- `RemovableMedia`: whether the medium can be taken out.

This step is needed because Windows reports external USB hard disks as
`DRIVE_FIXED`, the same as the internal system disk. Example from a test run:

```
DriveLetter DriveType FileSystemLabel      scanDevices() result
----------- --------- ---------------      --------------------
C           Fixed     Windows              skipped  (internal, SATA/NVMe)
D           Fixed     My Passport          found    (BusTypeUsb)
```

**No "insert a disk" message box:** an empty card reader can make Windows show
a "There is no disk in the drive" dialog. `SetThreadErrorMode(SEM_FAILCRITICALERRORS)`
turns this off for the worker thread during the check, and the old mode is
restored afterwards.

**Text conversion:** Windows returns UTF-16 (`wchar_t`). `toUtf8()` converts
it with `WideCharToMultiByte(CP_UTF8, ...)`.

---

## 8. Thread safety

| Function          | May be called from                      | Note                                         |
|-------------------|-----------------------------------------|----------------------------------------------|
| `start()`         | **one** controlling thread (e.g. GUI)   | do not call at the same time as `stop()`     |
| `stop()`          | the same controlling thread             | **never** from inside the callback           |
| `isRunning()`     | any thread                              | atomic                                       |
| `setCallback()`   | any thread                              | protected by `m_devMtx`                      |
| `getDevices()`    | any thread, also inside the callback    | returns a copy                               |
| `scanDevices()`   | any thread                              | static, has no shared state                  |
| `getVersion()`    | any thread                              |                                              |

**Rules for the callback:**

1. It runs in the **worker thread**. Do not touch GUI elements there. Forward
   the event with `CallAfter()` (wxWidgets) or a similar mechanism.
2. Keep it **short**. Until it returns, no further check runs.
3. Do **not** call `stop()` or destroy the `RemoveableDev` object inside it.
4. Any variables it captures by reference must stay alive until `stop()` has
   returned.

---

## 9. Limitations and known behaviour

- **Linux: only mounted devices.** A stick that is plugged in but not mounted
  is not reported. Ubuntu **desktop** mounts automatically. On a server
  without a desktop, mount the device yourself, for example
  `udisksctl mount -b /dev/sdb1`.
- **One entry per partition or drive letter.** A USB disk with two partitions
  produces two `DeviceInfo` entries (two mount folders or two drive letters).
- **Delay:** a change is noticed **up to 2 seconds** after mounting or
  removal. The interval is set in `thrdFn()` (`2000ms`).
- **First check:** devices that are already connected are reported as "added"
  (see 7.3).
- **WSL:** Linux under WSL2 has no access to USB or SD devices, so
  `scanDevices()` finds nothing there. Test the Linux part on a real Ubuntu
  installation, and the Windows part with the Windows build.
- **Linux label:** taken from the mount folder name. If the device was mounted
  by hand at a folder such as `/mnt/usb`, the label is `usb`.
- **Windows mount folders:** volumes that are mounted into an NTFS folder
  instead of a drive letter are not found, because only drive letters are
  checked.
- **Unsafe removal:** if a device is pulled out without ejecting it, Linux may
  keep the mount entry until it is cleaned up, so the "removed" report can be
  late.

---

## 10. Troubleshooting

**No console output on Windows.**
A GUI-subsystem `.exe` has no console, so `std::cout` output is discarded.
Build the main project as a console program:

```bash
cmake --preset windows-release -DAPP_WIN_CONSOLE=ON
cmake --build --preset windows-release
```

To turn it off again for a release version, configure with
`-DAPP_WIN_CONSOLE=OFF`.

**Linux: the USB stick is not found.**
Check whether it is mounted:

```bash
grep /dev/sd /proc/self/mounts           # is there a line for the stick?
readlink -f /sys/class/block/sdb1        # does the path contain "/usb"?
cat /sys/block/sdb/removable
```

**Windows: a USB disk is not found.**
Check whether it has a drive letter in *Disk Management* (`diskmgmt.msc`),
and look at the drive types in PowerShell:

```powershell
Get-Volume | ? DriveLetter | ft DriveLetter,DriveType,FileSystemLabel
Get-Disk | ft Number,FriendlyName,BusType
```

The drive must be `Removable`, or `Fixed` with `BusType` set to `USB`, `SD` or
`MMC`. Drives on other buses, such as Thunderbolt NVMe enclosures that report
`NVMe`, are deliberately treated as internal (see section 11).

**Linker error `undefined reference to pthread_create`.**
The thread library is missing. With CMake, link the `removeableDev` target
(it brings `Threads::Threads` along). Without CMake, add `-pthread`.

**The program aborts on exit with `terminate called without an active exception`.**
A `std::thread` was destroyed while still running. This happens if the object
is freed in an unusual way, for example with `memset`, or through a raw pointer
to a copy. Destroy the `RemoveableDev` object normally (`delete`,
`unique_ptr`, or by letting it go out of scope), so that the destructor calls
`stop()`.

**Windows: `std::thread` is not found when compiling.**
The `win32` thread variant of MinGW is being used. Use
`x86_64-w64-mingw32-g++-posix`, which the toolchain file already sets.

---

## 11. Extending the library

| Change                                   | Where                                                              |
|------------------------------------------|--------------------------------------------------------------------|
| Different check interval                 | `thrdFn()` in `removeableDev.cpp`: `2000ms`                        |
| No console output from the library       | `checkDevices()`: remove the two `std::cout` lines                 |
| Accept more bus types (e.g. NVMe, 1394)  | `isUsbOrSdBus()` in `scanDevices_windows.cpp`                      |
| Accept more Linux paths                  | `isRemovableBlockDevice()` in `scanDevices_linux.cpp`              |
| More device data (file system, size)     | add fields to `DeviceInfo`, fill them in both `scanDevices_*.cpp`  |
| Support macOS                            | add `scanDevices_macos.cpp` (e.g. walk `/Volumes`) and select it in `CMakeLists.txt` |

Rules for keeping both platforms working:

- Both `scanDevices_*.cpp` files must implement
  `std::vector<DeviceInfo> RemoveableDev::scanDevices()` with the **same
  meaning**.
- Do not include platform headers such as `<windows.h>` or `<sys/...>` in the
  public header `removeableDev.hpp`. Keep them in the `private/src` files so
  that programs using the library stay platform-independent.
- Each `DeviceInfo` field must contain UTF-8 text.
