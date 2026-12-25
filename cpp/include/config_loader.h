#pragma once

#include "base_config.h"
#include <concepts>
#include <expected>
#include <string>
#include <string_view>
#include <utility>
#include <yaml-cpp/yaml.h>

/**
 * @class ConfigLoader
 * @brief Utility class to load generic configurations without exceptions or
 * mutable output parameters.
 */
class ConfigLoader {
public:
  [[nodiscard]] static constexpr auto errorToString(ConfigError error) noexcept
      -> std::string_view {
    switch (error) {
    case ConfigError::EmptyPath:
      return "Configuration path is empty";
    case ConfigError::FileNotFound:
      return "Configuration file not found";
    case ConfigError::YamlParseError:
      return "Failed to parse YAML file";
    case ConfigError::InvalidYamlRoot:
      return "YAML root must be a mapping";
    case ConfigError::MissingRequiredKey:
      return "Required configuration key is missing";
    case ConfigError::UnknownBackend:
      return "Unknown configuration backend";
    case ConfigError::InvalidBackend:
      return "Invalid configuration file name format";
    }
    return "Unknown configuration error";
  }

  /**
   * @brief Extracts the backend name from a `config_<backend>.yaml` path.
   */
  [[nodiscard]] static auto extractBackendFromFileName(
      std::string_view yaml_path) -> std::expected<std::string, ConfigError>;

  /**
   * @brief Parses a configuration file against a read-only schema without
   * mutating the caller's instance.
   */
  [[nodiscard]] static auto parseYamlFile(const BaseConfig &schema,
                                          std::string_view yaml_path)
      -> std::expected<ParsedConfig, ConfigError>;

  /**
   * @brief Resolves backend (explicit arg -> env var -> default) and parses
   * `config_<backend>.yaml` from `schema.config_dir`.
   */
  [[nodiscard]] static auto parse(const BaseConfig &schema,
                                  int explicit_backend = -1)
      -> std::expected<ParsedConfig, ConfigError>;

  /**
   * @brief Typed helper loading a YAML file into a ConfigT value.
   */
  template <std::derived_from<BaseConfig> ConfigT>
  [[nodiscard]] static auto loadFromYamlFile(std::string_view yaml_path,
                                             ConfigT config = ConfigT{})
      -> std::expected<ConfigT, ConfigError> {
    auto parsed = parseYamlFile(config, yaml_path);
    if (!parsed) {
      return std::unexpected(parsed.error());
    }
    config.applyParsed(std::move(*parsed));
    return config;
  }

  /**
   * @brief Typed helper resolving backend and loading YAML into a ConfigT
   * value.
   */
  template <std::derived_from<BaseConfig> ConfigT>
  [[nodiscard]] static auto load(int explicit_backend = -1,
                                 ConfigT config = ConfigT{})
      -> std::expected<ConfigT, ConfigError> {
    auto parsed = parse(config, explicit_backend);
    if (!parsed) {
      return std::unexpected(parsed.error());
    }
    config.applyParsed(std::move(*parsed));
    return config;
  }

private:
  [[nodiscard]] static auto parseYamlNode(const BaseConfig &schema,
                                          const YAML::Node &node,
                                          int backend_id)
      -> std::expected<ParsedConfig, ConfigError>;

  [[nodiscard]] static auto nodeToString(const YAML::Node &node) -> std::string;

  [[nodiscard]] static auto toLowerAscii(std::string_view input) -> std::string;

  [[nodiscard]] static auto getEnv(std::string_view key,
                                   std::string_view default_value = "")
      -> std::string;

  static constexpr const char *KEY_BACKEND = "backend";
  static constexpr const char *FILE_PREFIX = "config_";
  static constexpr const char *FILE_EXT = ".yaml";
};
