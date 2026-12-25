# C++ API

Include `base_config.h` and `config_loader.h` (links `config_utils::config_utils`, `yaml-cpp`).

- `BaseConfig`: structured schema holding backend maps, `backend_env_key`, `required_keys`, `params`, and `extra_params`.
- `ConfigLoader::load<ConfigT>()` / `loadFromYamlFile<ConfigT>(path)` / `parse(schema)` / `parseYamlFile(schema, path)` / `extractBackendFromFileName(path)` — all return `std::expected<..., ConfigError>` with zero mutable output parameters or exceptions.
