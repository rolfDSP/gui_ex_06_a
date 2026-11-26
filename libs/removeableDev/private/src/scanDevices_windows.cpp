// Windows implementation of RemoveableDev::scanDevices()
//
// Checks every drive letter. A drive counts as removable when
//   - Windows reports it as DRIVE_REMOVABLE (USB sticks, most SD cards), or
//   - it is a DRIVE_FIXED disk connected via USB / SD / MMC (USB HDDs and
//     SSDs report themselves as "fixed", so the bus type is queried).
// Card readers without a card inserted are skipped (no volume mounted).

#include "removeableDev.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winioctl.h>

namespace {

std::string toUtf8(const wchar_t* w)
{
    int len = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    if (len <= 1) return {};
    std::string s(static_cast<size_t>(len - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w, -1, s.data(), len, nullptr, nullptr);
    return s;
}

// Ask the storage driver how the disk behind "X:" is connected
bool isUsbOrSdBus(wchar_t letter)
{
    wchar_t volPath[] = L"\\\\.\\X:";
    volPath[4] = letter;

    // access 0: query only, no administrator rights needed
    HANDLE h = CreateFileW(volPath, 0, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;

    STORAGE_PROPERTY_QUERY query{};
    query.PropertyId = StorageDeviceProperty;
    query.QueryType  = PropertyStandardQuery;

    STORAGE_DEVICE_DESCRIPTOR desc{};
    DWORD bytes = 0;
    BOOL ok = DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY,
                              &query, sizeof(query), &desc, sizeof(desc), &bytes, nullptr);
    CloseHandle(h);
    if (!ok) return false;

    return desc.RemovableMedia ||
           desc.BusType == BusTypeUsb ||
           desc.BusType == BusTypeSd  ||
           desc.BusType == BusTypeMmc;
}

} // namespace

std::vector<DeviceInfo> RemoveableDev::scanDevices()
{
    std::vector<DeviceInfo> result;

    // no "There is no disk in the drive" message boxes for empty card readers
    DWORD oldMode = 0;
    SetThreadErrorMode(SEM_FAILCRITICALERRORS, &oldMode);

    DWORD drives = GetLogicalDrives();
    for (int i = 0; i < 26; ++i) {
        if (!(drives & (1u << i))) continue;

        const wchar_t letter = static_cast<wchar_t>(L'A' + i);
        wchar_t root[] = L"X:\\";
        root[0] = letter;

        UINT type = GetDriveTypeW(root);
        if (type != DRIVE_REMOVABLE && type != DRIVE_FIXED) continue;   // skip CD, network, RAM disks
        if (type == DRIVE_FIXED && !isUsbOrSdBus(letter)) continue;     // internal disk

        // fails if no medium is inserted (e.g. empty SD card reader)
        wchar_t label[MAX_PATH + 1] = {};
        if (!GetVolumeInformationW(root, label, MAX_PATH + 1,
                                   nullptr, nullptr, nullptr, nullptr, 0)) {
            continue;
        }

        DeviceInfo info;
        info.mountPath = toUtf8(root);                      // "E:\"
        info.device    = info.mountPath.substr(0, 2);      // "E:"
        info.label     = toUtf8(label);
        result.push_back(std::move(info));
    }

    SetThreadErrorMode(oldMode, nullptr);
    return result;
}
