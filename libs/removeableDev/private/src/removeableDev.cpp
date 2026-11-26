#include "removeableDev.hpp"

#include <algorithm>
#include <chrono>
#include <iostream>

RemoveableDev::RemoveableDev() :
    m_bRunning(false)
{

}

RemoveableDev::~RemoveableDev()
{
    // a std::thread that is still joinable on destruction calls std::terminate()
    stop();
}

void RemoveableDev::start()
{
    if (m_thread.joinable()) {
        return;   // already running
    }

    m_bRunning = true;
    m_thread = std::thread(&RemoveableDev::thrdFn, this);
}

void RemoveableDev::stop()
{
    {
        std::lock_guard<std::mutex> lock(m_mtx);
        m_bRunning = false;
    }
    m_cv.notify_all();

    if (m_thread.joinable()) {
        m_thread.join();
    }
}

bool RemoveableDev::isRunning() const
{
    return m_bRunning;
}

std::string RemoveableDev::getVersion() const
{
    return "V 1.0.0";
}

void RemoveableDev::setCallback(DeviceCallback cb)
{
    std::lock_guard<std::mutex> lock(m_devMtx);
    m_callback = std::move(cb);
}

std::vector<DeviceInfo> RemoveableDev::getDevices() const
{
    std::lock_guard<std::mutex> lock(m_devMtx);
    return m_devices;
}

// Compare the current scan with the previous one and report the differences.
// Devices already plugged in when the thread starts are reported as "added".
void RemoveableDev::checkDevices()
{
    auto contains = [](const std::vector<DeviceInfo>& list, const DeviceInfo& d) {
        return std::any_of(list.begin(), list.end(), [&](const DeviceInfo& x) {
            return x.mountPath == d.mountPath && x.device == d.device;
        });
    };

    std::vector<DeviceInfo> current = scanDevices();
    std::vector<DeviceInfo> added, removed;
    DeviceCallback cb;
    {
        std::lock_guard<std::mutex> lock(m_devMtx);
        for (const auto& d : current)   if (!contains(m_devices, d)) added.push_back(d);
        for (const auto& d : m_devices) if (!contains(current, d))   removed.push_back(d);
        m_devices = std::move(current);
        cb = m_callback;
    }

    // report without holding the lock, so the callback may call getDevices()
    for (const auto& d : removed) {
        std::cout << "Device removed: " << d.device << " (" << d.mountPath << ")" << std::endl;
        if (cb) cb(d, false);
    }
    for (const auto& d : added) {
        std::cout << "Device added:   " << d.device << " -> " << d.mountPath
                  << (d.label.empty() ? "" : "  [" + d.label + "]") << std::endl;
        if (cb) cb(d, true);
    }
}

void RemoveableDev::thrdFn()
{
    using namespace std::chrono_literals;

    std::unique_lock<std::mutex> lock(m_mtx);
    while (m_bRunning) {
        lock.unlock();

        checkDevices();   // poll for added / removed removable devices

        lock.lock();
        // sleep until the next cycle, but wake up immediately on stop()
        m_cv.wait_for(lock, 2000ms, [this] { return !m_bRunning; });
    }
}
