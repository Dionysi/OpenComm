#pragma once

#include "types.h"

#include <vector>
#include <CL/cl.h>


namespace core
{

	namespace cl
	{
		enum class Vendor
		{
			NVIDIA,
			AMD,
			Intel,
			Other
		};

		enum class DeviceType
		{
			CPU,
			GPU,
			Other
		};

		struct DeviceInfo
		{
			/*
			* OpenCL device identifier.
			*/
			cl_device_id deviceId;

			/*
			* Device vendor.
			*/
			Vendor vendor;
			/*
			* Type of compute device.
			*/
			DeviceType deviceType;
		};
		
		/*
		* OpenCL compute context.
		*/
		class Context
		{
			
		public:
			
			/*
			* Retrieve all OpenCL-capable compute devices.
			*/
			static std::vector<DeviceInfo> EnumerateDevices();


		};

	}; // End of namespace cl.

}; // End of namespace core.


