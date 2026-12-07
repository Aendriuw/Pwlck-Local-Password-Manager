#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

using json = nlohmann::json;

constexpr int UNKNOWN_OPT = 1;
constexpr int NOARGS_RET = 2;
constexpr int INTERNAL_ERR_RET = 166;
constexpr int INITIAL_JSON_FORMAT = 1;

enum class Scenario { NoArgs, Help, Other };

class Command {
public:
	Command(const std::vector<std::string> &argv) : options_(argv) {}

	/**
	 * Handles a given command.
	 */
	int handle_command() {
		Scenario scenario = Scenario::NoArgs;

		for (const std::string &s : options_) {
			if (s == "-h" || s == "--help") {
				scenario = Scenario::Help;
			} else {
				scenario = Scenario::Other;

				print_other(s);
				break;
			}
		}

		switch (scenario) {
			case Scenario::Help:
				print_help();
				return 0;
			case Scenario::NoArgs:
				print_one_line_hint();
				return NOARGS_RET;
			case Scenario::Other:
				return UNKNOWN_OPT;
		}

		/* This should never happen. Added for compiler. */
		return INTERNAL_ERR_RET;
	}

private:
	/**
	 * Prints help message for `pwlck -h` or `pwlck --help`.
	 */
	void print_help() const {
		std::cout << "Usage: pwlck [options]\n"
		             "Options:\n"
		             "  -h, --help    Show this help and exit\n";
	}

	/**
	 * Prints one_line hint for `pwlck`.
	 */
	void print_one_line_hint() const {
		std::cerr << "Usage: pwlck [options]. Try 'pwlck --help'\n";
	}

	/**
	 * Prints error message for unknown options.
	 */
	void print_other(const std::string &s) const {
		std::cerr << "Unknown option: \"" << s << "\".\n";
	}

	std::vector<std::string> options_;
};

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

	/**
	 * Prints all current entries' username, grouped by domain.
	 * If there are no entries prints a "No entries in the vault." message.
	 */
	void list_entries() const {
		if (accounts_.empty()) {
			std::cout << "No entries in the vault.\n";
			return;
		}

		for (const auto &[curr_domain, curr_entries] : accounts_) {
			std::cout << "Domain: \"" << curr_domain
			          << "\"\n"
			             "{\n";

			for (const auto &entry : curr_entries) {
				std::cout << std::string(4, ' ') << "username: \""
				          << entry.username << "\"\n";
			}

			std::cout << "}\n";
		}

		std::cout << "\n";
	}

	/**
	 * Returns an array of entries for a domain if it exists, or std::nullopt
	 * otherwise.
	 */
	std::optional<std::vector<Entry>>
	get_entries(const std::string &domain) const {
		std::string normal_domain = normalise_string(domain);
		auto it = accounts_.find(normal_domain);

		if (it == accounts_.end()) {
			return std::nullopt;
		}

		return it->second;
	}

	/**
	 * Returns an entry with a given domain and username if it exists, or
	 * std::nullopt otherwise.
	 */
	std::optional<Entry> get_entry(const std::string &domain,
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

	/**
	 * Attempts to remove an entry specified by domain and username from the
	 * Entry List. Returns true if succesfully removed, or false otherwise.
	 */
	bool remove_entry(const std::string &domain, const std::string &username) {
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

	const std::map<std::string, std::vector<Entry>> &get_accounts() const {
		return accounts_;
	}

private:
	/**
	 * Returns the normalised domain.
	 */
	std::string normalise_string(const std::string &domain) const {
		std::string normal_domain = domain;
		std::transform(normal_domain.begin(), normal_domain.end(),
		               normal_domain.begin(),
		               [](unsigned char c) { return std::tolower(c); });

		return normal_domain;
	}

	/**
	 * Returns true if the given username has a valid format, or false
	 * otherwise.
	 */
	bool check_username_format(const std::string &username) const {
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

	/**
	 * Returns true if the given domain has a valid format, or false otherwise.
	 */
	bool check_domain_format(const std::string &domain) const {
		for (unsigned char c : domain) {
			if (std::isspace(c) || std::iscntrl(c)) {
				return false;
			}
		}

		return true;
	}

	/**
	 * Returns true if the given password has a valid format, or false
	 * otherwise.
	 */
	static bool check_password_format(const std::string &password) {
		for (unsigned char c : password) {
			if (std::iscntrl(c)) {
				return false;
			}
		}

		return true;
	}

	/**
	 * Returns true if the given string has valid UTF-8 charceters.
	 */
	static bool check_valid_utf8(const std::string &str) {
		try {
			json(str).dump();
			return true;
		} catch (const json::type_error &) {
			return false;
		}
	}

	std::map<std::string, std::vector<Entry>> accounts_;
};

enum class SaveRet { Ok, FileErr, DirErr, RenameErr };
enum class LoadRet { Ok, FileErr, NotJson, WrongJsonFmt, WrongContentFmt };

class VaultFile {
public:
	VaultFile(const fs::path &dir) : file_(dir / "vault.json"), dir_(dir) {}

	/**
	 * Loads the accounts from a given file inside the given entry list.
	 * The accounts are added and the accounts already present in the given
	 * entry list won't be modified, even if an account for the same domain
	 * with the same username is given in the file.
	 *
	 * Returns LoadRet::Ok if the load succeeded.
	 *
	 * If the given file is not Json it returns LoadRet::NotJson.
	 * If the given file does not respect the json format it returns
	 * LoadRet::WrongJsonFmt.
	 * If the file could not be opened it returns LoadRet::FileErr.
	 *
	 * If the file does not respect the specified Content Format it returns
	 * LoadRet::WrongContentFmt. Currently there is only one content format
	 * that has the value INITIAL_JSON_FORMAT.
	 */
	LoadRet load(EntryList &el, const std::string &vault_file) {
		EntryList el_tmp = el;

		std::ifstream in(vault_file);
		if (!in) {
			return LoadRet::FileErr;
		}

		json j;

		LoadRet vault_check_res = check_json_vault(in, j);
		if (vault_check_res != LoadRet::Ok) {
			return vault_check_res;
		}

		for (const auto &domain : j["domains"]) {
			for (const auto &account : domain["accounts"]) {
				if (el_tmp.get_entry(domain["domain"], account["username"]) !=
				    std::nullopt) {
					continue;
				}

				if (el_tmp.add_entry(domain["domain"], account["username"],
				                     account["password"]) != AddRet::Ok) {
					return LoadRet::WrongContentFmt;
				}
			}
		}

		el = el_tmp;

		return LoadRet::Ok;
	}

	/**
	 * Saves the content of an Entry List inside the
	 * ~/.local/share/pwlck/vault.json file. The file and directories are
	 * created if needed.
	 *
	 * If the write fails, the content from the file will not be affected.
	 *
	 * Returns SaveRet::Ok if the save succeeded, SaveRet::DirErr if the
	 * directory could not be created or secured, SaveRet::FileErr if the
	 * temporary file could not be written or secured, or SaveRet::RenameErr if
	 * it could not replace the vault file.
	 */
	SaveRet save(const EntryList &el) {
		std::error_code ec;

		fs::create_directories(dir_, ec);
		if (ec) {
			return SaveRet::DirErr;
		}

		fs::permissions(dir_, fs::perms::owner_all, ec);
		if (ec) {
			return SaveRet::DirErr;
		}

		fs::path tmp_vault_file = dir_ / "vault_tmp.json";
		std::ofstream out(tmp_vault_file.string());
		if (!out) {
			return SaveRet::FileErr;
		}

		fs::permissions(tmp_vault_file,
		                fs::perms::owner_read | fs::perms::owner_write, ec);
		if (ec) {
			fs::remove(tmp_vault_file.string());
			return SaveRet::FileErr;
		}

		json j = json::object();
		j["format_version"] = INITIAL_JSON_FORMAT;
		j["domains"] = json::array();

		const std::map<std::string, std::vector<EntryList::Entry>> &accounts =
		    el.get_accounts();

		for (const auto &[curr_domain, curr_entries] : accounts) {
			json item;

			item["domain"] = curr_domain;
			item["accounts"] = json::array();
			for (const auto &entry : curr_entries) {
				json json_entry;

				json_entry["username"] = entry.username;
				json_entry["password"] = entry.password;

				item["accounts"].push_back(json_entry);
			}

			j["domains"].push_back(item);
		}

		out << j.dump(4) << '\n';
		out.close();

		if (!out) {
			fs::remove(tmp_vault_file.string());
			return SaveRet::FileErr;
		}

		fs::rename(tmp_vault_file.string(), file_.string(), ec);
		if (ec) {
			fs::remove(tmp_vault_file.string());
			return SaveRet::RenameErr;
		}

		return SaveRet::Ok;
	}

private:
	/**
	 * Checks if the given json file has a valid format.
	 */
	static LoadRet check_json_vault(std::ifstream &in, json &j) {
		j = json::parse(in, nullptr, false);

		if (j.is_discarded()) {
			return LoadRet::NotJson;
		}

		if (!j.is_object()) {
			return LoadRet::WrongJsonFmt;
		}

		if (!j.contains("format_version") ||
		    !j["format_version"].is_number_integer() ||
		    j["format_version"] != INITIAL_JSON_FORMAT ||
		    !j.contains("domains") || !j["domains"].is_array()) {
			return LoadRet::WrongContentFmt;
		}

		for (const auto &domain : j["domains"]) {
			if (!domain.is_object()) {
				return LoadRet::WrongJsonFmt;
			}

			if (!domain.contains("domain") || !domain.contains("accounts") ||
			    !domain["accounts"].is_array() ||
			    !domain["domain"].is_string()) {
				return LoadRet::WrongContentFmt;
			}

			for (const auto &account : domain["accounts"]) {
				if (!account.is_object()) {
					return LoadRet::WrongJsonFmt;
				}

				if (!account.contains("username") ||
				    !account.contains("password") ||
				    !account["username"].is_string() ||
				    !account["password"].is_string()) {
					return LoadRet::WrongContentFmt;
				}
			}
		}

		return LoadRet::Ok;
	}

	fs::path file_;
	fs::path dir_;
};

int main(int argc, char *argv[]) {
	std::vector<std::string> args(argv + 1, argv + argc);
	auto command_ptr = std::make_unique<Command>(args);

	return command_ptr->handle_command();
}
