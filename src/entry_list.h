#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

enum class AddRet {
	Ok,
	NoDomain,
	NoUsername,
	NoPassword,
	Duplicate,
	WrongUsernameFmt,
	WrongDomainFmt,
	WrongPasswordFmt,
	InvalidUtfChars
};

class EntryList {
public:
	struct Entry {
		std::string username, password;
	};

	/**
	 * Adds an entry to the Entry List.
	 * If the entry was added succesfully it returns AddRet::Ok.
	 * If the entry has an empty field it will return AddRet::NoDomain,
	 * AddRet::NoUsername or AddRet::NoPassword accordingly.
	 *
	 * A domain can only have one entry with a certain name. If in the current's
	 * entry domain there already is one with the same username, it will return
	 * AddRet::Duplicate.
	 *
	 * If a domain has a wrong format (contains white spaces or control
	 * characters) it will return AddRet::WrongDomainFmt. If a username has a
	 * wrong format (starts or ends with white spaces or contains control
	 * characters) it will return AddRet::WrongUsernameFmt.
	 */
	AddRet add_entry(const std::string &domain, const std::string &username,
	                 const std::string &password);

	/**
	 * Prints all current entries' username, grouped by domain.
	 * If there are no entries prints a "No entries in the vault." message.
	 */
	void list_entries() const;

	/**
	 * Returns an array of entries for a domain if it exists, or std::nullopt
	 * otherwise.
	 */
	std::optional<std::vector<Entry>>
	get_entries(const std::string &domain) const;

	/**
	 * Returns an entry with a given domain and username if it exists, or
	 * std::nullopt otherwise.
	 */
	std::optional<Entry> get_entry(const std::string &domain,
	                               const std::string &username) const;

	/**
	 * Attempts to remove an entry specified by domain and username from the
	 * Entry List. Returns true if succesfully removed, or false otherwise.
	 */
	bool remove_entry(const std::string &domain, const std::string &username);

	const std::map<std::string, std::vector<Entry>> &get_accounts() const;

private:
	/**
	 * Returns the normalised domain.
	 */
	std::string normalise_string(const std::string &domain) const;

	/**
	 * Returns true if the given username has a valid format, or false
	 * otherwise.
	 */
	bool check_username_format(const std::string &username) const;

	/**
	 * Returns true if the given domain has a valid format, or false otherwise.
	 */
	bool check_domain_format(const std::string &domain) const;

	/**
	 * Returns true if the given password has a valid format, or false
	 * otherwise.
	 */
	static bool check_password_format(const std::string &password);

	/**
	 * Returns true if the given string has valid UTF-8 charceters.
	 */
	static bool check_valid_utf8(const std::string &str);

	std::map<std::string, std::vector<Entry>> accounts_;
};
