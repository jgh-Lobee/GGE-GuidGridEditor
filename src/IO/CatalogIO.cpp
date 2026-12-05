#include "Map/Catalog.hpp"

#include <nlohmann/json.hpp>

#include "CatalogIO.hpp"
#include "FileIO.hpp"

using json = nlohmann::json;

static bool IsSafePath(const std::string& s) {
	std::filesystem::path p = Utf8::ToPath(s);

	if (p.empty() || p.has_root_name() || p.has_root_directory()) return false;

	for (const auto& part : p.lexically_normal()) {
		if (part == "..") return false;
	}

	return true;
}
	
void from_json(const nlohmann::json& j, CatalogEntry& ce)
{
	j.at("guid").get_to(ce.guid);
	j.at("localId").get_to(ce.localId);
	j.at("name").get_to(ce.name);
	j.at("type").get_to(ce.type);

	j.at("placement").get_to(ce.placement);
	if (ce.placement != "grid" && ce.placement != "object" && !ce.placement.empty()) {
		throw std::runtime_error("Placement must be either \"grid\" or \"object\", got \"" + ce.placement + "\"");
	}

	ce.thumbnail = j.value("thumbnail", "");
	if (!ce.thumbnail.empty() && !IsSafePath(ce.thumbnail)) {
		throw std::runtime_error("Thumbnail path must be a relative path inside GridMapCache, got \"" + ce.thumbnail + "\"");
	}
	ce.thumbnailSource = j.value("thumbnailSource", "");

	auto ps = j.value("pixelSize", std::vector<int>());
	if (ps.size() == 2) {
		ce.pixelSize = { ps[0], ps[1] };
	}
	else if (!ps.empty()) {
		throw std::runtime_error("pixelSize must be [x, y]");
	}

	auto sp = j.value("spritePivot", std::vector<float>());
	if (sp.size() == 2) {
		ce.spritePivot = { sp[0], sp[1] };
	}
	else if (!sp.empty()) {
		throw std::runtime_error("spritePivot must be [x, y]");
	}

	ce.pixelsPerUnit = j.value("pixelsPerUnit", 0.f);
	if (!ce.placement.empty() && ce.pixelSize.x > 0 && ce.pixelsPerUnit <= 0) {
		throw std::runtime_error("pixelsPerUnit must be bigger than 0 when pixelSize is set");
	}
}

std::optional<std::filesystem::path> CatalogIO::FindCatalogPath(const std::filesystem::path& gridmap)
{
	for (auto dir = gridmap.parent_path(); dir.has_relative_path(); dir = dir.parent_path()) {
		if (dir.filename() == "Assets") {
			auto c = dir.parent_path() / "GridMapCache" / "catalog.json";

			std::error_code ec;
			if (std::filesystem::is_regular_file(c, ec)) return c;
		}
	}
	return std::nullopt;
}

CatalogData CatalogIO::LoadCatalogData(const std::filesystem::path& path, std::vector<std::string>& warnings)
{
	auto file = FileIO::Read(path);
	json j = json::parse(file);

	CatalogData cd;

	j.at("format").get_to(cd.format);
	j.at("unityVersion").get_to(cd.unityVersion);
	
	const json& assets = j.at("assets");
	for (size_t i = 0; i < assets.size(); ++i) {
		try {
			cd.assets.push_back(assets[i].get<CatalogEntry>());
		}
		catch (const std::exception& e) {
			const json& a = assets[i];
			std::string name = a.is_object() ? a.value("name", "?") : "?";
			warnings.push_back("Catalog entry " + std::to_string(i) + " \"" + name + "\" skipped: " + e.what());
		}
	}
	
	return cd;
}

std::string CatalogIO::MissingReason(const std::filesystem::path& gridmap)
{
	for (auto dir = gridmap.parent_path(); dir.has_relative_path(); dir = dir.parent_path()) {
		if (dir.filename() == "Assets") {
			auto c = dir.parent_path() / "GridMapCache" / "catalog.json";

			return Utf8::FromPath(c) + " not found (run Tools/GridMap/Export Catalog in Unity Editor)";
		}
	}

	return "Map is not inside a Unity project's Assets folder";
}
