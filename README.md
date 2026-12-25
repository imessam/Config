# Config

Standalone **C++23** and **Python** YAML + environment variable configuration loader (`BaseConfig`, `ConfigLoader`, `ConfigError` with `std::expected` value-returning APIs).

## CMake Submodule Usage

```cmake
include(${CMAKE_CURRENT_LIST_DIR}/Config/cpp/src/CMakeLists.txt)
target_link_libraries(my_target PUBLIC config_utils::config_utils)
```

Headers: `#include "base_config.h"`, `#include "config_loader.h"`.

## Standalone Build & Test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTS=ON
cmake --build build -j$(nproc)
ctest --test-dir build --output-on-failure
pytest
```
