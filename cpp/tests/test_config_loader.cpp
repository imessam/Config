#include "config_loader.h"
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <string>

struct TestConfig : public BaseConfig {
  enum class BACKEND : std::uint8_t { VAL1, VAL2 };
  TestConfig() {
    this->str_to_enum = {{"val1", static_cast<int>(BACKEND::VAL1)},
                         {"val2", static_cast<int>(BACKEND::VAL2)}};
    this->enum_to_str = {{static_cast<int>(BACKEND::VAL1), "val1"},
                         {static_cast<int>(BACKEND::VAL2), "val2"}};
    this->backend_env_key = "TEST_BACKEND";
    this->default_backend = static_cast<int>(BACKEND::VAL1);
    this->current_backend = static_cast<int>(BACKEND::VAL1);
    this->params = {{"dummy_key", "default_val"}};
#ifdef SOURCE_ROOT_CONFIG
    this->config_dir = std::string(SOURCE_ROOT_CONFIG) + "/configs";
#else
    this->config_dir = "configs";
#endif
  }
};

class ConfigLoaderTest : public ::testing::Test {
protected:
  void SetUp() override {
    unsetenv("TEST_BACKEND"); // NOLINT
  }
};

TEST_F(ConfigLoaderTest, DefaultValues) {
  TestConfig config;
  EXPECT_EQ(config.params["dummy_key"], "default_val");
  EXPECT_FALSE(config.setBackend("unknown").has_value());
  EXPECT_EQ(config.current_backend,
            static_cast<int>(TestConfig::BACKEND::VAL1));
}

TEST_F(ConfigLoaderTest, BackendSelection) {
  setenv("TEST_BACKEND", "val2", 1); // NOLINT
  const auto loaded_val2 = ConfigLoader::load<TestConfig>();
  ASSERT_TRUE(loaded_val2.has_value());
  EXPECT_EQ(loaded_val2->current_backend,
            static_cast<int>(TestConfig::BACKEND::VAL2));

  setenv("TEST_BACKEND", "val1", 1); // NOLINT
  const auto loaded_val1 = ConfigLoader::load<TestConfig>();
  ASSERT_TRUE(loaded_val1.has_value());
  EXPECT_EQ(loaded_val1->current_backend,
            static_cast<int>(TestConfig::BACKEND::VAL1));
}

TEST_F(ConfigLoaderTest, YamlValuesLoaded) {
  setenv("TEST_BACKEND", "val2", 1); // NOLINT
  const auto loaded = ConfigLoader::load<TestConfig>();
  ASSERT_TRUE(loaded.has_value());
  EXPECT_EQ(loaded->params.at("dummy_key"), "yaml_val2_override");
  EXPECT_EQ(loaded->current_backend,
            static_cast<int>(TestConfig::BACKEND::VAL2));
}

TEST_F(ConfigLoaderTest, ErrorPathsReturnExpectedCodes) {
  EXPECT_EQ(ConfigLoader::extractBackendFromFileName("").error(),
            ConfigError::EmptyPath);
  EXPECT_EQ(ConfigLoader::extractBackendFromFileName("bad.yaml").error(),
            ConfigError::InvalidBackend);
  EXPECT_EQ(ConfigLoader::loadFromYamlFile<TestConfig>(
                "/tmp/nonexistent_config_val1.yaml")
                .error(),
            ConfigError::FileNotFound);

  setenv("TEST_BACKEND", "nope", 1); // NOLINT
  EXPECT_EQ(ConfigLoader::load<TestConfig>().error(),
            ConfigError::UnknownBackend);

  const auto tmp_path =
      std::filesystem::temp_directory_path() / "config_missing_req.yaml";
  {
    std::ofstream out(tmp_path);
    out << "backend: val1\n";
  }
  TestConfig schema;
  schema.required_keys = {"needed_key"};
  EXPECT_EQ(ConfigLoader::parseYamlFile(schema, tmp_path.string()).error(),
            ConfigError::MissingRequiredKey);
  std::filesystem::remove(tmp_path);
  EXPECT_FALSE(
      ConfigLoader::errorToString(ConfigError::MissingRequiredKey).empty());
}