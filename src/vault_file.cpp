#include "vault_file.h"

#include <fstream>
#include <nlohmann/json.hpp>
#include <system_error>

namespace fs = std::filesystem;

using json = nlohmann::json;

VaultFile::VaultFile(const fs::path &dir)
    : file_(dir / "vault.json"), dir_(dir) {}

LoadRet VaultFile::load(EntryList &el, const std::string &vault_file) {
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

SaveRet VaultFile::save(const EntryList &el) {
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

LoadRet VaultFile::check_json_vault(std::ifstream &in, json &j) {
	j = json::parse(in, nullptr, false);

	if (j.is_discarded()) {
		return LoadRet::NotJson;
	}

	if (!j.is_object()) {
		return LoadRet::WrongJsonFmt;
	}

	if (!j.contains("format_version") ||
	    !j["format_version"].is_number_integer() ||
	    j["format_version"] != INITIAL_JSON_FORMAT || !j.contains("domains") ||
	    !j["domains"].is_array()) {
		return LoadRet::WrongContentFmt;
	}

	for (const auto &domain : j["domains"]) {
		if (!domain.is_object()) {
			return LoadRet::WrongJsonFmt;
		}

		if (!domain.contains("domain") || !domain.contains("accounts") ||
		    !domain["accounts"].is_array() || !domain["domain"].is_string()) {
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
