#pragma once

#include "entry_list.h"

#include <filesystem>
#include <iosfwd>
#include <nlohmann/json_fwd.hpp>
#include <string>

constexpr int INITIAL_JSON_FORMAT = 1;

enum class SaveRet { Ok, FileErr, DirErr, RenameErr };
enum class LoadRet { Ok, FileErr, NotJson, WrongJsonFmt, WrongContentFmt };

class VaultFile {
public:
	VaultFile(const std::filesystem::path &dir);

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
	LoadRet load(EntryList &el, const std::string &vault_file);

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
	SaveRet save(const EntryList &el);

private:
	/**
	 * Checks if the given json file has a valid format.
	 */
	static LoadRet check_json_vault(std::ifstream &in, nlohmann::json &j);

	std::filesystem::path file_;
	std::filesystem::path dir_;
};
