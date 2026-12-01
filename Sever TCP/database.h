#pragma once

#include <string>

namespace db {

	enum class LoginResult { Ok, NoSuchUser, WrongPassword };

	bool init(const std::string& filename);
	bool user_exists(const std::string& login);
	bool register_user(const std::string& login, const std::string& pass);
	LoginResult login(const std::string& login, const std::string& pass);

} 
