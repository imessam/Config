from abc import ABC
from typing import Dict, List, Optional


class BaseConfig(ABC):
    """Abstract base configuration class for YAML/env-driven modules."""

    def __init__(self) -> None:
        self.backend: int = 0
        self.default_backend: int = 0
        self.backend_env_key: str = ""
        self.config_dir: str = ""
        self.str_to_enum: Dict[str, int] = {}
        self.enum_to_str: Dict[int, str] = {}
        self.required_keys: List[str] = []
        self.params: Dict[str, str] = {}
        self.extra_params: Dict[str, str] = {}

    def get_backend_name(self, backend: Optional[int] = None) -> str:
        target = self.backend if backend is None else backend
        return self.enum_to_str.get(target, "")

    def get_default_backend_name(self) -> str:
        return self.enum_to_str.get(self.default_backend, "")

    def set_backend(self, name: str) -> None:
        self.backend = self.str_to_enum.get(name, self.default_backend)

    def set_backend_by_id(self, backend: int) -> None:
        self.backend = backend if backend in self.enum_to_str else self.default_backend
