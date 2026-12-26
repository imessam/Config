from pathlib import Path

import pytest

from config import BaseConfig, ConfigLoader


class _SampleConfig(BaseConfig):
    def __init__(self, config_dir: str) -> None:
        super().__init__()
        self.str_to_enum = {"alpha": 0, "beta": 1}
        self.enum_to_str = {0: "alpha", 1: "beta"}
        self.backend_env_key = "CV_CORE_TEST_BACKEND"
        self.default_backend = 0
        self.backend = 0
        self.config_dir = config_dir
        self.required_keys = ["model_path"]
        self.params = {"model_path": "", "threshold": "0.5"}


def test_config_loader_yaml_and_env(tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> None:
    yaml_file = tmp_path / "config_beta.yaml"
    yaml_file.write_text("model_path: foo.onnx\nthreshold: 0.75\nextra_flag: true\n", encoding="utf-8")
    monkeypatch.setenv("CV_CORE_TEST_BACKEND", "beta")

    cfg = _SampleConfig(str(tmp_path))
    ConfigLoader.load(cfg)
    assert cfg.get_backend_name() == "beta"
    assert cfg.params["model_path"] == "foo.onnx"
    assert cfg.params["threshold"] == "0.75"
    assert cfg.extra_params["extra_flag"] == "True"
    assert ConfigLoader.extract_backend_from_filename(str(yaml_file)) == "beta"
