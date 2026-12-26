# Changelog

## Unreleased (`feat/initial-config`)

- Initial standalone repository extracted from `ComputerVision-core`.
- Provides `config_utils::config_utils` CMake STATIC target (`base_config.h`, `config_loader.h`, `demo_config.h`) and Python `config` package.
- Adds GTest suite, pytest suite, `clang-tidy`, MkDocs docs, and GitHub Actions CI.
- **refactor:** upgrade to C++23 (`cxx_std_23`), restore `cpp/cmake/common.cmake`, introduce `enum class ConfigError` and `ParsedConfig`, and eliminate exceptions and mutable out-parameters from `ConfigLoader`.
