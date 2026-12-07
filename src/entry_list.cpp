#include "entry_list.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

AddRet EntryList::add_entry(const std::string &domain,
                            const std::string &username,
                            const std::string &password) {
	if (domain.empty()) {
		return AddRet::NoDomain;
	}

	if (username.empty()) {
		return AddRet::NoUsername;
	}

	if (password.empty()) {
		return AddRet::NoPassword;
	}

	if (!check_username_format(username)) {
		return AddRet::WrongUsernameFmt;
	}

	if (!check_domain_format(domain)) {
		return AddRet::WrongDomainFmt;
	}

	if (!check_password_format(password)) {
		return AddRet::WrongPasswordFmt;
	}

	if (!check_valid_utf8(domain) || !check_valid_utf8(username) ||
	    !check_valid_utf8(password)) {
		return AddRet::InvalidUtfChars;
	}

	std::string normal_domain = normalise_string(domain);
	Entry aux_entry = {username, password};

	if (accounts_.find(normal_domain) == accounts_.end()) {
		accounts_[normal_domain].push_back(aux_entry);
	} else {
		auto &curr_entries = accounts_[normal_domain];
		auto pos =
		    std::lower_bound(curr_entries.begin(), curr_entries.end(),
		                     aux_entry, [](const Entry &a, const Entry &b) {
			                     return a.username < b.username;
		                     });

		if (pos != curr_entries.end() && pos->username == username) {
			return AddRet::Duplicate;
		}

		curr_entries.insert(pos, aux_entry);
	}

	return AddRet::Ok;
}

void EntryList::list_entries() const {
	if (accounts_.empty()) {
		std::cout << "No entries in the vault.\n";
		return;
	}

	for (const auto &[curr_domain, curr_entries] : accounts_) {
		std::cout << "Domain: \"" << curr_domain
		          << "\"\n"
		             "{\n";

		for (const auto &entry : curr_entries) {
			std::cout << std::string(4, ' ') << "username: \"" << entry.username
			          << "\"\n";
		}

		std::cout << "}\n";
	}

	std::cout << "\n";
}

std::optional<std::vector<EntryList::Entry>>
EntryList::get_entries(const std::string &domain) const {
	std::string normal_domain = normalise_string(domain);
	auto it = accounts_.find(normal_domain);

	if (it == accounts_.end()) {
		return std::nullopt;
	}

	return it->second;
}

std::optional<EntryList::Entry>
EntryList::get_entry(const std::string &domain,
                     const std::string &username) const {
	std::optional<std::vector<Entry>> curr_entries = get_entries(domain);

	if (curr_entries == std::nullopt) {
		return std::nullopt;
	}

	for (const auto &entry : *curr_entries) {
		if (entry.username == username) {
			return entry;
		}
	}

	return std::nullopt;
}

bool EntryList::remove_entry(const std::string &domain,
                             const std::string &username) {
	std::string normal_domain = normalise_string(domain);
	auto it = accounts_.find(normal_domain);

	if (it == accounts_.end()) {
		return false;
	}

	auto &curr_entries = it->second;

	std::size_t idx = 0;
	for (const auto &entry : curr_entries) {
		if (entry.username == username) {
			curr_entries.erase(curr_entries.begin() + idx);

			if (curr_entries.empty()) {
				accounts_.erase(it);
			}

			return true;
		}

		idx++;
	}

	return false;
}

const std::map<std::string, std::vector<EntryList::Entry>> &
EntryList::get_accounts() const {
	return accounts_;
}

std::string EntryList::normalise_string(const std::string &domain) const {
	std::string normal_domain = domain;
	std::transform(normal_domain.begin(), normal_domain.end(),
	               normal_domain.begin(),
	               [](unsigned char c) { return std::tolower(c); });

	return normal_domain;
}

bool EntryList::check_username_format(const std::string &username) const {
	if (std::isspace(static_cast<unsigned char>(username[0])) ||
	    std::isspace(
	        static_cast<unsigned char>(username[username.size() - 1]))) {
		return false;
	}

	for (unsigned char c : username) {
		if (std::iscntrl(c)) {
			return false;
		}
	}

	return true;
}

bool EntryList::check_domain_format(const std::string &domain) const {
	for (unsigned char c : domain) {
		if (std::isspace(c) || std::iscntrl(c)) {
			return false;
		}
	}

	return true;
}

bool EntryList::check_password_format(const std::string &password) {
	for (unsigned char c : password) {
		if (std::iscntrl(c)) {
			return false;
		}
	}

	return true;
}

bool EntryList::check_valid_utf8(const std::string &str) {
	try {
		json(str).dump();
		return true;
	} catch (const json::type_error &) {
		return false;
	}
}
