#include "Map/Catalog.hpp"

#include <filesystem>
#include <nlohmann/json.hpp>
#include <fstream>
#include "CatalogIO.hpp"

using json = nlohmann::json;


void from_json(const nlohmann::json& j, CatalogEntry& ce)
{
	j.at("guid").get_to(ce.guid);
	j.at("localId").get_to(ce.localId);
	j.at("name").get_to(ce.name);
	j.at("type").get_to(ce.type);
	j.at("placement").get_to(ce.placement);
	ce.thumbnail = j.value("thumbnail", "");
	ce.thumbnailSource = j.value("thumbnailSource", "");

	ce.pixelsPerUnit = j.value("pixelsPerUnit", 0.f);;
	if (ce.pixelSize.x > 0 && ce.pixelsPerUnit <= 0) {
		throw std::runtime_error("pixelsPerUnit must be bigger than 0 when pixelSize is set");
	}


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

}

std::optional<std::filesystem::path> CatalogIO::FindCatalogPath(const std::filesystem::path& gridmap)
{
	for (auto dir = gridmap.parent_path(); dir.has_relative_path(); dir = dir.parent_path()) {
		if (dir.filename() == "Assets") {
			auto c = dir.parent_path() / "GridMapCache" / "catalog.json";

			if (std::filesystem::exists(c)) return c;
		}
	}
	return std::nullopt;
}

CatalogData CatalogIO::LoadCatalogData(const std::filesystem::path& path, std::vector<std::string>& warnings)
{
	std::ifstream file(path);
	if (!file) throw std::runtime_error("Cannot Open Catalog File");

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
			std::string guid = assets[i].is_object() ? assets[i].value("guid", "?") : "?";
			warnings.push_back("catalog entry " + std::to_string(i) + " (" + guid + ") skipped : " + e.what());
		}
	}
	
	return cd;
}

