#pragma once
#include "OCMProjectData.h"
#include "version.h"

namespace app
{
	/*
	* Serialization helper class for OCMProjectData. Used to read/write project
	* data from/to disk. Currently, the project is converted to 
	*/
	class OCMProjectSerliazation
	{

	public:
		OCMProjectSerliazation() = delete;
		~OCMProjectSerliazation() = delete;

		
		static void SerializeProject(OCMProjectData& data);

	};

}; // End of namespace app.