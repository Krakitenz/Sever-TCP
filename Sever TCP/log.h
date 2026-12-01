#pragma once

#include <string>

namespace logger {

	enum class Level { Info, Warn, Error };

	void set_file(const std::string& path);

	void info(const std::string& msg);
	void warn(const std::string& msg);
	void error(const std::string& msg);

} 
#pragma once
