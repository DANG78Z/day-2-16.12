from main import build_cli


def test_cli_runs_commands_and_handles_invalid_input(tmp_path) -> None:
    commands = iter(
        [
            "add First task | 3 | work",
            "done 1",
            "filter --status done",
            "stats",
            "undo",
            f"report {tmp_path / 'report.md'}",
            "add ab | 9",
            "exit",
        ]
    )
    output: list[str] = []
    cli = build_cli(
        str(tmp_path / "tasks.json"),
        str(tmp_path / "taskflow.log"),
        lambda _prompt: next(commands),
        output.append,
    )

    cli.run()

    assert any("Added #1" in line for line in output)
    assert any("Completed #1" in line for line in output)
    assert any("Last task change undone" in line for line in output)
    assert (tmp_path / "report.md").exists()
    assert any("[Error]" in line for line in output)
    assert (tmp_path / "tasks.json").exists()
