#include "config_loader.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>

auto ConfigLoader::extractBackendFromFileName(std::string_view yaml_path)
    -> std::expected<std::string, ConfigError> {
  if (yaml_path.empty()) {
    std::cerr << "ConfigLoader :: YAML path is empty\n";
    return std::unexpected(ConfigError::EmptyPath);
  }

  const std::filesystem::path file_path(yaml_path);
  const std::string filename = file_path.filename().string();
  if (!filename.starts_with(FILE_PREFIX) || !filename.ends_with(FILE_EXT)) {
    std::cerr << "ConfigLoader :: Invalid YAML file name format: " << yaml_path
              << '\n';
    return std::unexpected(ConfigError::InvalidBackend);
  }

  const auto prefix_len = std::string_view(FILE_PREFIX).size();
  const auto ext_len = std::string_view(FILE_EXT).size();
  if (filename.size() <= prefix_len + ext_len) {
    std::cerr << "ConfigLoader :: Missing backend name in file: " << yaml_path
              << '\n';
    return std::unexpected(ConfigError::InvalidBackend);
  }

  const std::string backend_name =
      filename.substr(prefix_len, filename.size() - prefix_len - ext_len);
  return toLowerAscii(backend_name);
}

auto ConfigLoader::parseYamlFile(const BaseConfig &schema,
                                 std::string_view yaml_path)
    -> std::expected<ParsedConfig, ConfigError> {
  if (yaml_path.empty()) {
    std::cerr << "ConfigLoader :: YAML path is empty\n";
    return std::unexpected(ConfigError::EmptyPath);
  }

  const std::filesystem::path path_obj(yaml_path);
  if (!std::filesystem::exists(path_obj)) {
    std::cerr << "ConfigLoader :: YAML file not found: " << yaml_path << '\n';
    return std::unexpected(ConfigError::FileNotFound);
  }

  YAML::Node node;
  try {
    node = YAML::LoadFile(std::string(yaml_path));
  } catch (const std::exception &exc) {
    std::cerr << "ConfigLoader :: Error parsing YAML " << yaml_path << ": "
              << exc.what() << '\n';
    return std::unexpected(ConfigError::YamlParseError);
  }

  if (!node.IsMap()) {
    std::cerr << "ConfigLoader :: YAML root must be a mapping: " << yaml_path
              << '\n';
    return std::unexpected(ConfigError::InvalidYamlRoot);
  }

  std::string backend_name;
  if (node[KEY_BACKEND] && node[KEY_BACKEND].IsScalar()) {
    backend_name = toLowerAscii(node[KEY_BACKEND].as<std::string>());
  } else {
    auto extracted = extractBackendFromFileName(yaml_path);
    if (!extracted) {
      return std::unexpected(extracted.error());
    }
    backend_name = *extracted;
  }

  auto backend_iter = schema.str_to_enum.find(backend_name);
  if (backend_iter == schema.str_to_enum.end()) {
    std::cerr << "ConfigLoader :: Unknown backend '" << backend_name
              << "' in " << yaml_path << '\n';
    return std::unexpected(ConfigError::UnknownBackend);
  }

  return parseYamlNode(schema, node, backend_iter->second);
}

auto ConfigLoader::parse(const BaseConfig &schema, int explicit_backend)
    -> std::expected<ParsedConfig, ConfigError> {
  std::string backend_name = schema.getBackendName(explicit_backend);
  if (backend_name.empty()) {
    backend_name =
        getEnv(schema.backend_env_key, schema.getDefaultBackendName());
  }

  auto backend_iter = schema.str_to_enum.find(backend_name);
  if (backend_iter == schema.str_to_enum.end()) {
    std::cerr << "ConfigLoader :: Unknown backend '" << backend_name << "'\n";
    return std::unexpected(ConfigError::UnknownBackend);
  }

  const std::string target_filename =
      std::string(FILE_PREFIX) + backend_name + FILE_EXT;
  std::string yaml_path;
  try {
    if (std::filesystem::exists(schema.config_dir)) {
      const std::filesystem::path exact_path =
          std::filesystem::path(schema.config_dir) / target_filename;
      if (std::filesystem::is_regular_file(exact_path)) {
        yaml_path = exact_path.string();
      } else {
        const std::string target_prefix =
            std::string(FILE_PREFIX) + backend_name;
        for (const auto &entry :
             std::filesystem::directory_iterator(schema.config_dir)) {
          if (!entry.is_regular_file()) {
            continue;
          }
          const std::string filename = entry.path().filename().string();
          if (filename.starts_with(target_prefix) &&
              filename.ends_with(FILE_EXT)) {
            yaml_path = entry.path().string();
            break;
          }
        }
      }
    }
  } catch (const std::exception &exc) {
    std::cerr << "ConfigLoader :: Error scanning configs dir "
              << schema.config_dir << ": " << exc.what() << '\n';
    return std::unexpected(ConfigError::FileNotFound);
  }

  if (yaml_path.empty()) {
    std::cerr << "ConfigLoader :: Could not find config file for backend '"
              << backend_name << "' in " << schema.config_dir << '\n';
    return std::unexpected(ConfigError::FileNotFound);
  }

  auto parsed = parseYamlFile(schema, yaml_path);
  if (!parsed) {
    return std::unexpected(parsed.error());
  }
  parsed->current_backend = backend_iter->second;
  return parsed;
}

auto ConfigLoader::parseYamlNode(const BaseConfig &schema,
                                 const YAML::Node &node, int backend_id)
    -> std::expected<ParsedConfig, ConfigError> {
  ParsedConfig result;
  result.current_backend = backend_id;
  result.params = schema.params;
  result.extra_params = schema.extra_params;

  for (const auto &req_key : schema.required_keys) {
    if (!node[req_key]) {
      std::cerr << "ConfigLoader :: required key '" << req_key
                << "' is missing\n";
      return std::unexpected(ConfigError::MissingRequiredKey);
    }
    result.params[req_key] = nodeToString(node[req_key]);
  }

  for (const auto &entry : schema.params) {
    const bool is_required =
        std::ranges::find(schema.required_keys, entry.first) !=
        schema.required_keys.end();
    if (is_required) {
      continue;
    }
    if (node[entry.first]) {
      result.params[entry.first] = nodeToString(node[entry.first]);
    }
  }

  for (const auto &entry : node) {
    const auto key = entry.first.as<std::string>();
    if (!result.params.contains(key) && key != KEY_BACKEND) {
      result.extra_params[key] = nodeToString(entry.second);
    }
  }

  return result;
}

auto ConfigLoader::nodeToString(const YAML::Node &node) -> std::string {
  if (node.IsScalar()) {
    return node.as<std::string>();
  }
  std::stringstream stream;
  stream << node;
  return stream.str();
}

auto ConfigLoader::toLowerAscii(std::string_view input) -> std::string {
  std::string out(input);
  std::ranges::transform(out, out.begin(), [](unsigned char chr) -> char {
    return static_cast<char>(std::tolower(chr));
  });
  return out;
}

auto ConfigLoader::getEnv(std::string_view key, std::string_view default_value)
    -> std::string {
  if (key.empty()) {
    return std::string(default_value);
  }
  const std::string key_str(key);
  const char *val =
      std::getenv(key_str.c_str()); // NOLINT(concurrency-mt-unsafe)
  if (val == nullptr) {
    return std::string(default_value);
  }
  return toLowerAscii(val);
}
