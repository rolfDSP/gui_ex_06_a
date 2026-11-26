// Linux implementation of RemoveableDev::scanDevices()
//
// Reads the mount table (/proc/self/mounts) and keeps every mounted block
// device that sits on a USB bus, on an SD/MMC card, or is flagged removable
// in sysfs. Note: only MOUNTED devices are found. Ubuntu desktop mounts them
// automatically under /media/<user>/<label>; on a server use udisksctl/mount.

#include "removeableDev.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace {

// /proc/mounts escapes space, tab, newline and backslash as octal (\040 ...)
std::string unescapeMountField(const std::string& s)
{
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 3 < s.size() &&
            s[i + 1] >= '0' && s[i + 1] <= '7' &&
            s[i + 2] >= '0' && s[i + 2] <= '7' &&
            s[i + 3] >= '0' && s[i + 3] <= '7') {
            out += static_cast<char>((s[i + 1] - '0') * 64 + (s[i + 2] - '0') * 8 + (s[i + 3] - '0'));
            i += 3;
        } else {
            out += s[i];
        }
    }
    return out;
}

std::string readFirstLine(const fs::path& p)
{
    std::ifstream f(p);
    std::string line;
    std::getline(f, line);
    return line;
}

// e.g. "/dev/sdb1" -> true if sdb is a USB / SD / removable disk
bool isRemovableBlockDevice(const std::string& devPath)
{
    std::error_code ec;
    // resolve /dev/disk/by-uuid/... and similar symlinks to /dev/sdXN
    fs::path dev = fs::canonical(devPath, ec);
    if (ec) return false;

    // /sys/class/block/sdb1 -> /sys/devices/.../usb2/.../block/sdb/sdb1
    fs::path sysPath = fs::canonical(fs::path("/sys/class/block") / dev.filename(), ec);
    if (ec) return false;

    fs::path disk = fs::exists(sysPath / "partition") ? sysPath.parent_path() : sysPath;
    const std::string s = disk.string();

    if (s.find("/usb") != std::string::npos) return true;   // USB stick, USB HDD/SSD, USB card reader
    if (s.find("/mmc") != std::string::npos) return true;   // built-in SD card slot (mmcblkN)
    return readFirstLine(disk / "removable") == "1";        // other removable media
}

} // namespace

std::vector<DeviceInfo> RemoveableDev::scanDevices()
{
    std::vector<DeviceInfo> result;

    std::ifstream mounts("/proc/self/mounts");
    std::string line;
    while (std::getline(mounts, line)) {
        std::istringstream iss(line);
        std::string device, mountPoint;
        if (!(iss >> device >> mountPoint)) continue;
        if (device.rfind("/dev/", 0) != 0) continue;   // skip proc, tmpfs, ...

        device     = unescapeMountField(device);
        mountPoint = unescapeMountField(mountPoint);
        if (!isRemovableBlockDevice(device)) continue;

        DeviceInfo info;
        info.device    = device;
        info.mountPath = mountPoint;
        // Ubuntu automount uses the volume label as the folder name
        info.label     = fs::path(mountPoint).filename().string();
        result.push_back(std::move(info));
    }
    return result;
}
