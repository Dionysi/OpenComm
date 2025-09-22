#include "OCMProjectSerialization.h"
#include <nlohmann/json.hpp>
#include "version.h"
#include <core/debug/Log.h>

using json = nlohmann::json;


namespace app
{


	void OCMProjectSerliazation::SerializeProject(OCMProjectData& data)
	{


		for (auto& actor : data.actorData)
		{
			json j = actor;
			core::Debug::Log(j.dump(4).c_str());
		}

		// Conver to json.
		//json j = data;

		//core::Debug::Log(j.dump(4).c_str());
	}

}; // End of namespace app.