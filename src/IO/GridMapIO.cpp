#include "GridMapIO.hpp"
#include "FileIO.hpp"

using json = nlohmann::json;

void from_json(const nlohmann::json& j, AssetRef& a)
{
	j.at("guid").get_to(a.guid);
	j.at("localId").get_to(a.localId);
}

void from_json(const nlohmann::json& j, Layer& l)
{
	j.at("id").get_to(l.id);

	j.at("asset").get_to(l.asset);

	std::string kind = j.at("kind");
	if (kind == "tile") {
		l.kind = LayerKind::Tile;
	}
	else if (kind == "object") {
		l.kind = LayerKind::Object;
	}
	else {
		throw std::runtime_error("Layer \"" + l.id + "\": Kind must be \"tile\" or \"object\", got \"" + kind + "\"");
	}

	auto fp = j.value("footprint", std::vector<int>());
	if (fp.size() == 2) {
		if (fp[0] <= 0 || fp[1] <= 0) {
			throw std::runtime_error("Layer \"" + l.id + "\": Footprint must be bigger than 0");
		}

		l.footprint = { fp[0], fp[1] };
	}
	else if (!fp.empty()) {
		throw std::runtime_error("Layer \"" + l.id + "\": Footprint must be [width, height]");
	}

	if (j.contains("cells")) {
		const json& c = j.at("cells");
		if (!c.is_array()) {
			throw std::runtime_error("Layer \"" + l.id + "\": Cells must be array");
		}
		if (c.size() % 2) {
			throw std::runtime_error("Layer \"" + l.id + "\": Cells must be x, y pairs");
		}

		for (size_t i = 0; i < c.size(); i += 2) {
			if (!c[i].is_number_integer() || !c[i + 1].is_number_integer()) {
				throw std::runtime_error("Layer \"" + l.id + "\": cells[" + std::to_string(i) + "] is not an integer");
			}
			l.cells.push_back({ c[i].get<int>(), c[i + 1].get<int>() });
		}
	}
}

void from_json(const nlohmann::json& j, GridSetting& gs)
{
	auto s = j.value("cellSize", std::vector<float>());

	if (s.size() == 3) {
		if (s[0] <= 0 || s[1] <= 0) {
			throw std::runtime_error("Grid: cellSize must be bigger than 0");
		}

		gs.cellSize = { s[0], s[1], s[2] };
	}
	else if (!s.empty()) {
		throw std::runtime_error("Grid: cellSize must be [x, y, z]");
	}

	auto g = j.value("cellGap", std::vector<float>());
	if (g.size() == 3) {
		if (g[0] < 0 || g[1] < 0) {
			throw std::runtime_error("Grid: cellGap must be at least 0");
		}
		gs.cellGap = { g[0], g[1], g[2] };
	}
	else if (!g.empty()) {
		throw std::runtime_error("Grid: cellGap must be [x, y, z]");
	}

}

void from_json(const nlohmann::json& j, GridMap& gm)
{
	j.at("format").get_to(gm.format);
	if (gm.format != 1) {
		throw std::runtime_error("Unsupported format: " + std::to_string(gm.format) + " (This GGE reads format 1, the file may be from a newer version)");
	}

	j.at("grid").get_to(gm.grid);

	auto p = j.value("pivot", std::vector<float>());
	if (p.size() == 2) {
		gm.pivot = { p[0], p[1] };
	}
	else if (!p.empty()) {
		throw std::runtime_error("Pivot must be [x, y]");
	}

	j.at("layers").get_to(gm.layers);

}

void GridMapIO::SaveGridMap(const std::filesystem::path& path, const GridMap& map, const nlohmann::ordered_json& source)
{
	nlohmann::ordered_json out = source;
	nlohmann::ordered_json layers = nlohmann::ordered_json::array();

	for (const Layer& l : map.layers) {
		nlohmann::ordered_json o;

		o["id"] = l.id;
		o["kind"] = l.kind == LayerKind::Tile ? "tile" : "object";
		o["asset"] = { { "guid", l.asset.guid },{ "localId",l.asset.localId } };
		o["footprint"] = l.footprint.x > 0 ? nlohmann::ordered_json::array({ l.footprint.x, l.footprint.y }) : nlohmann::ordered_json::array();
		
		nlohmann::ordered_json cells = nlohmann::ordered_json::array();

		for (glm::ivec2 c : l.cells) {
			cells.push_back(c.x);
			cells.push_back(c.y);
		}

		o["cells"] = cells;

		layers.push_back(o);
	}
	out["layers"] = layers;

	FileIO::Write(path, out.dump(4));
}

GridMap GridMapIO::LoadGridMap(const std::filesystem::path& path, nlohmann::ordered_json& source)
{
	source = nlohmann::ordered_json::parse(FileIO::Read(path));

	return json(source).get<GridMap>();
}

nlohmann::ordered_json GridMapIO::NewSource(const GridParams& params)
{
	nlohmann::ordered_json j;

	j["format"] = 1;
	params.WriteTo(j);
	j["layers"] = nlohmann::ordered_json::array();

	return j;
}