#include "Context.h"
#include "clError.h"
#include <cstring>
#include "core/debug/Log.h"

namespace core
{

	namespace cl
	{



		std::vector<DeviceInfo> Context::EnumerateDevices()
		{
			// Retrieve all platforms for the system.
			uint32 platformCount;
			CL_CHECK(clGetPlatformIDs(0, NULL, &platformCount));

			// No OpenCL compute devices available.
			if (platformCount == 0)
			{
				return std::vector<DeviceInfo>{};
			}

			// Retrieve available platforms.
			std::vector<cl_platform_id> platforms;
			platforms.resize(platformCount);
			CL_CHECK(clGetPlatformIDs(platformCount, platforms.data(), NULL));


			std::vector<DeviceInfo> deviceInfos;

			// Enumerate the device information for each platform's devices.
			for (const cl_platform_id& platform : platforms)
			{
				DeviceInfo deviceInfo{};
				deviceInfo.vendor = Vendor::Other;

				// Retrieve the platform vendor.
				char pname[512];
				CL_CHECK(clGetPlatformInfo(platform, CL_PLATFORM_VENDOR, sizeof(pname), pname, NULL));

				// Parse the platform name.
				if (strstr(pname, "NVIDIA")) deviceInfo.vendor = Vendor::NVIDIA;
				else if (strstr(pname, "AMD")) deviceInfo.vendor = Vendor::AMD;
				else if (strstr(pname, "Intel")) deviceInfo.vendor = Vendor::Intel;

				// Retrieve all available devices for the platform.
				uint32 deviceCount;
				CL_CHECK(clGetDeviceIDs(platform, CL_DEVICE_TYPE_ALL, 0, NULL, &deviceCount));
				std::vector<cl_device_id> devices;
				devices.resize(deviceCount);
				CL_CHECK(clGetDeviceIDs(platform, CL_DEVICE_TYPE_ALL, deviceCount, devices.data(), NULL));

				// Go over each device.
				for (const cl_device_id& device : devices)
				{
					// Set the device type.
					cl_device_type deviceType;
					CL_CHECK(clGetDeviceInfo(device, CL_DEVICE_TYPE, sizeof(deviceType), &deviceType, NULL));

					switch (deviceType)
					{
					case CL_DEVICE_TYPE_CPU:
						deviceInfo.deviceType = DeviceType::CPU;
						break;
					case CL_DEVICE_TYPE_GPU:
						deviceInfo.deviceType = DeviceType::GPU;
						break;
					default:
						deviceInfo.deviceType = DeviceType::Other;
						break;
					}
				}

				deviceInfos.push_back(deviceInfo);
				
			}


			return deviceInfos;
		}

	}; // End of namespace cl.

}; // End of namespace core.