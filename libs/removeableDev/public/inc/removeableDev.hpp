#pragma once

#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// A mounted removable device (USB stick, USB HDD/SSD, SD card)
struct DeviceInfo
{
    std::string mountPath;   // Linux: e.g. "/media/rolf/SDCARD", Windows: e.g. "E:\"
    std::string device;      // Linux: e.g. "/dev/sdb1",          Windows: e.g. "E:"
    std::string label;       // volume label (may be empty)
};

class RemoveableDev
{
public:
    // Called from the WORKER THREAD when a device was added (added == true)
    // or removed (added == false). In a wxWidgets GUI forward it to the GUI
    // thread, e.g. with wxTheApp->CallAfter(...), before touching any window.
    using DeviceCallback = std::function<void(const DeviceInfo& dev, bool added)>;

    RemoveableDev();
    ~RemoveableDev();

    // owns a running thread -> must not be copied
    RemoveableDev(const RemoveableDev&) = delete;
    RemoveableDev& operator=(const RemoveableDev&) = delete;

    void start();   // starts the worker thread (no-op if already running)
    void stop();    // signals the worker thread to end and waits for it

    bool isRunning() const;
    std::string getVersion() const;

    void setCallback(DeviceCallback cb);       // set before or after start()
    std::vector<DeviceInfo> getDevices() const; // currently mounted removable devices

    // One-shot scan of all currently mounted removable devices (Linux/Windows)
    static std::vector<DeviceInfo> scanDevices();

private:
    void thrdFn();  // worker thread function
    void checkDevices();

    std::thread             m_thread;
    std::atomic<bool>       m_bRunning;
    std::mutex              m_mtx;
    std::condition_variable m_cv;      // wakes the worker early on stop()

    mutable std::mutex      m_devMtx;  // protects m_devices and m_callback
    std::vector<DeviceInfo> m_devices;
    DeviceCallback          m_callback;
};
