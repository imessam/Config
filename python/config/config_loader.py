import os
import re
from pathlib import Path
from typing import Any

import yaml

from .base_config import BaseConfig


class ConfigLoader:
    """Utility class to load generic YAML and environment configurations."""

    _NO_EXPLICIT_BACKEND = -1

    @staticmethod
    def extract_backend_from_filename(yaml_path: str) -> str:
        stem = Path(yaml_path).stem.lower()
        match = re.match(r"^config_([a-z0-9_]+)$", stem)
        return match.group(1) if match else ""

    @staticmethod
    def load_from_yaml_file(config: BaseConfig, yaml_path: str) -> None:
        with open(yaml_path, "r", encoding="utf-8") as handle:
            node = yaml.safe_load(handle)
        ConfigLoader._from_yaml(config, node)

    @staticmethod
    def load(config: BaseConfig, explicit_backend: int = _NO_EXPLICIT_BACKEND) -> None:
        backend_name = ""
        if explicit_backend != ConfigLoader._NO_EXPLICIT_BACKEND:
            backend_name = config.get_backend_name(explicit_backend)
        if not backend_name:
            backend_name = ConfigLoader._get_env(
                config.backend_env_key, config.get_default_backend_name()
            )

        target_prefix = f"config_{backend_name}"
        yaml_path = ""
        if config.config_dir and os.path.exists(config.config_dir):
            for filename in sorted(os.listdir(config.config_dir)):
                if filename.startswith(target_prefix) and filename.endswith(".yaml"):
                    yaml_path = os.path.join(config.config_dir, filename)
                    break

        if yaml_path:
            ConfigLoader.load_from_yaml_file(config, yaml_path)
        config.set_backend(backend_name)

    @staticmethod
    def _from_yaml(config: BaseConfig, node: Any) -> None:
        if not node:
            return
        for key in config.required_keys:
            if key in node:
                config.params[key] = str(node[key])
            else:
                raise RuntimeError(f"ConfigLoader :: required key '{key}' is missing")
        for key in list(config.params.keys()):
            if key in config.required_keys:
                continue
            if key in node:
                config.params[key] = str(node[key])
        for key, value in node.items():
            if key not in config.params and key != "backend":
                config.extra_params[key] = str(value)

    @staticmethod
    def _get_env(key: str, default_val: str = "") -> str:
        if not key:
            return default_val
        val = os.environ.get(key)
        return default_val if val is None else val.lower()
