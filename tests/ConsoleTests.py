import subprocess
import sys
import unittest


BINARY = sys.argv.pop(1)


def run_console(*lines):
    result = subprocess.run(
        [BINARY],
        input="\n".join(lines) + "\n",
        text=True,
        encoding="utf-8",
        capture_output=True,
        check=True,
        timeout=10,
    )
    if result.stderr:
        raise AssertionError(result.stderr)
    return result.stdout


class ConsoleTests(unittest.TestCase):
    def test_horizontal_tree_diagram(self):
        output = run_console("16", "1", "1 3 4 2 5", "16", "0")
        self.assertIn("Дерево:\nПустое дерево\n", output)
        self.assertIn(
            "Дерево:\n"
            "                +-- 5=5\n"
            "      +-- 4=4 --+\n"
            "3=3 --+\n"
            "      |         +-- 2=2\n"
            "      +-- 1=1 --+\n",
            output,
        )

    def test_diagram_with_nested_branches(self):
        output = run_console("1", "8 4 12 2 6 10 14 3", "16", "0")
        self.assertIn(
            "Дерево:\n"
            "                  +-- 14=14\n"
            "      +-- 12=12 --+\n"
            "      |           +-- 10=10\n"
            "8=8 --+\n"
            "      |           +-- 6=6\n"
            "      +-- 4=4 ----+\n"
            "                  |           +-- 3=3\n"
            "                  +-- 2=2 ----+\n",
            output,
        )

    def test_subtree_depends_on_insertion_order(self):
        output = run_console(
            "1", "8 4 12",
            "4", "6", "60",
            "8", "4",
            "9", "4 6",
            "9", "6 4",
            "6",
            "0",
        )
        for message in (
            "Поддерево: 4=4 6=60",
            "Поддерево найдено",
            "Поддерево не найдено",
            "Обход: 4=4 6=60 8=8 12=12",
        ):
            self.assertIn(message, output)
        self.assertNotIn("Ошибка:", output)

    def test_edit_and_transform(self):
        output = run_console(
            "4", "8", "80",
            "4", "4", "40",
            "4", "12", "120",
            "4", "6", "60",
            "4", "6", "999",
            "2", "6",
            "2", "9",
            "3", "8",
            "10", "11", "60", "12",
            "13", "6 4 12",
            "14", "16",
            "0",
        )
        for message in (
            "Запись добавлена", "Ключ уже существует",
            "Найдено значение: 60", "Не найден", "Удалён",
            "Map: 4=-40 6=-60 12=-120",
            "Where: 6=60 12=120", "Сумма: 220",
            "Ключи совпадают", "Слияние: 4=40 6=60 12=120",
            "Дерево:\nПустое дерево", "Узлов: 0, высота: 0",
        ):
            self.assertIn(message, output)

    def test_generation_and_bad_manual_input(self):
        output = run_console(
            "5", "6", "-3", "2", "42",
            "6",
            "1", "99 ошибки",
            "2", "99",
            "5", "7", "-3", "2", "42",
            "5", "1", "-3", "2", "-1",
            "6",
            "0",
        )
        self.assertEqual(output.count("Обход: -3=-3 -2=-2 -1=-1 0=0 1=1 2=2"), 2)
        self.assertIn("Не найден", output)
        self.assertEqual(output.count("Ошибка:"), 3)

    def test_repeatable_generation_and_end_of_input(self):
        lines = ("5", "10", "-1000000", "1000000", "99", "6", "4")
        first = run_console(*lines)
        self.assertEqual(first, run_console(*lines))
        self.assertIn("Узлов: 10", first)
        self.assertNotIn("Ошибка:", first)

    def test_invalid_input_preserves_tree(self):
        output = run_console(
            "4", "-2", "20", "4", "-3", "30",
            "1", "8 4=40", "4", "5", "ошибка", "9", "4:- 6:4",
            "6", "6", "0",
        )
        self.assertEqual(output.count("Ошибка:"), 3)
        self.assertEqual(output.count("Обход: -3=30 -2=20"), 2)

    def test_batch_insertion_and_merge(self):
        output = run_console("1", "3 2 3 1", "13", "4 3", "6", "0")
        self.assertIn("Добавлено: 3, дубликатов: 1", output)
        self.assertIn("Ключи различаются", output)
        self.assertIn("Слияние: 1=1 2=2 3=3 4=4", output)
        self.assertIn("Обход: 1=1 2=2 3=3\n", output)

    def test_empty_second_tree(self):
        output = run_console("1", "5", "9", "", "13", "", "0")
        self.assertIn("Поддерево найдено", output)
        self.assertIn("Слияние: 5=5", output)
        self.assertNotIn("Ошибка:", output)

    def test_set_operations(self):
        output = run_console("7", "4 2 4 1", "5 2 4", "7", "", "2", "0")
        for message in (
            "Объединение: 1 2 4 5",
            "Пересечение: 2 4",
            "Разность A и B: 1",
            "Разность B и A: 5",
            "A и B равны: нет",
            "Пересечение: пусто",
            "A входит в B: да",
            "B входит в A: нет",
        ):
            self.assertIn(message, output)


if __name__ == "__main__":
    unittest.main()
