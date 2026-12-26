#pragma once

#include <cstdint>
#include <expected>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

/**
 * @brief Error codes returned by BaseConfig and ConfigLoader operations.
 */
enum class ConfigError : std::uint8_t {
  EmptyPath,
  FileNotFound,
  YamlParseError,
  InvalidYamlRoot,
  MissingRequiredKey,
  UnknownBackend,
  InvalidBackend,
};

/**
 * @brief Parsed configuration snapshot returned without mutating caller inputs.
 */
struct ParsedConfig {
  int current_backend{0};
  std::map<std::string, std::string> params;
  std::map<std::string, std::string> extra_params;
};

/**
 * @struct BaseConfig
 * @brief Abstract base configuration structure for modules.
 *
 * Defines common fields, metadata, and backend mappings for configuration
 * loading. This structure must be derived by specific module configurations.
 */
struct BaseConfig {

  /**
   * @brief Virtual destructor to allow polymorphic destruction.
   * Made pure virtual to ensure BaseConfig is an abstract class.
   */
  virtual ~BaseConfig() = 0;

  /** @brief Defaulted copy constructor. */
  BaseConfig(const BaseConfig &) = default;

  /** @brief Defaulted copy assignment operator. */
  auto operator=(const BaseConfig &) -> BaseConfig & = default;

  /** @brief Defaulted move constructor. */
  BaseConfig(BaseConfig &&) = default;

  /** @brief Defaulted move assignment operator. */
  auto operator=(BaseConfig &&) -> BaseConfig & = default;

  /** @brief The current backend identifier (enum value). */
  int current_backend = 0;

  /** @brief The default backend identifier (enum value). */
  int default_backend = 0;

  /** @brief The environment variable key used to override the backend. */
  std::string backend_env_key;

  /** @brief The directory path where configuration files are located. */
  std::string config_dir;

  /** @brief Mapping from string names to backend enum values. */
  std::map<std::string, int> str_to_enum;

  /** @brief Mapping from backend enum values to string names. */
  std::map<int, std::string> enum_to_str;

  /** @brief List of keys that must be present in the configuration. */
  std::vector<std::string> required_keys;

  /** @brief Map of optional parameters and their default string values. */
  std::map<std::string, std::string> params;

  /** @brief Map to store any additional, unknown configuration parameters. */
  std::map<std::string, std::string> extra_params;

  /**
   * @brief Gets the string representation of the current backend.
   * @return The string name of the backend, or an empty string if not found.
   */
  [[nodiscard]] auto getBackendName() const -> std::string {
    auto iter = enum_to_str.find(this->current_backend);
    if (iter != enum_to_str.end()) {
      return iter->second;
    }
    return "";
  }

  [[nodiscard]] auto getBackendName(int backend) const -> std::string {
    auto iter = enum_to_str.find(backend);
    if (iter != enum_to_str.end()) {
      return iter->second;
    }
    return "";
  }

  /**
   * @brief Gets the string representation of the default backend.
   * @return The string name of the default backend, or an empty string if not
   * found.
   */
  [[nodiscard]] auto getDefaultBackendName() const -> std::string {
    auto iter = enum_to_str.find(default_backend);
    if (iter != enum_to_str.end()) {
      return iter->second;
    }
    return "";
  }

  /**
   * @brief Sets the current backend using its string representation.
   *
   * Leaves `current_backend` unchanged and returns ConfigError::UnknownBackend
   * if `name` is not registered in `str_to_enum`.
   */
  [[nodiscard]] auto setBackend(std::string_view name)
      -> std::expected<void, ConfigError> {
    auto iter = str_to_enum.find(std::string(name));
    if (iter == str_to_enum.end()) {
      return std::unexpected(ConfigError::UnknownBackend);
    }
    this->current_backend = iter->second;
    return {};
  }

  /**
   * @brief Apply a parsed configuration snapshot onto this instance.
   */
  void applyParsed(ParsedConfig parsed) {
    this->current_backend = parsed.current_backend;
    this->params = std::move(parsed.params);
    this->extra_params = std::move(parsed.extra_params);
  }

protected:
  /**
   * @brief Protected constructor to prevent direct instantiation.
   */
  BaseConfig() = default;
};

// Provide definition for pure virtual destructor
inline BaseConfig::~BaseConfig() = default;
