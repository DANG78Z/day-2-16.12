import json

import pytest

from taskflow.exceptions import StorageError
from taskflow.manager import TaskManager
from taskflow.models import Priority, Task
from taskflow.storage import JsonStorage


def test_missing_file_loads_as_empty_list(tmp_path) -> None:
    assert JsonStorage(tmp_path / "missing.json").load_all() == []


def test_json_round_trip_preserves_unicode_tags_and_backup(tmp_path) -> None:
    path = tmp_path / "data" / "tasks.json"
    storage = JsonStorage(path)
    task = Task(1, "Проверить сборку", Priority.HIGH, True, ["день-7"])
    storage.save_all([task])
    storage.save_all([])
    assert path.with_suffix(".bak").exists()
    assert storage.load_all() == []
    assert "Проверить сборку" in path.with_suffix(".bak").read_text(encoding="utf-8")
    assert JsonStorage(path.with_suffix(".bak")).load_all() == [task]


def test_manager_continues_ids_after_persisted_reload(tmp_path) -> None:
    storage = JsonStorage(tmp_path / "tasks.json")
    storage.save_all([Task(4, "Old task", Priority.MEDIUM)])
    assert TaskManager(storage).add_task("New task", 2).id == 5


@pytest.mark.parametrize(
    "content",
    ["{broken", "{}", '[{"id": 1, "title": "Missing fields"}]'],
)
def test_malformed_json_raises_storage_error(tmp_path, content: str) -> None:
    path = tmp_path / "tasks.json"
    path.write_text(content, encoding="utf-8")
    with pytest.raises(StorageError):
        JsonStorage(path).load_all()


def test_json_data_is_utf8_and_structured(tmp_path) -> None:
    path = tmp_path / "tasks.json"
    JsonStorage(path).save_all([Task(1, "Кириллица", Priority.LOW)])
    loaded_json = json.loads(path.read_text(encoding="utf-8"))
    assert loaded_json[0]["title"] == "Кириллица"
