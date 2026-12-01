#pragma once

#include <string>

namespace password {

	std::string hash(const std::string& plain);

	bool verify(const std::string& plain, const std::string& hash_with_salt);

} 
