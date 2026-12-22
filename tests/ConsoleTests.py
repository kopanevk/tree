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
    def test_diagram_for_empty_and_populated_tree(self):
        """Меню 16 — схема пустого и заполненного дерева."""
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
        """Меню 16 — расположение и соединение вложенных ветвей."""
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

    def test_extract_subtree_and_check_its_shape(self):
        """Меню 8, 9 — извлечение ветви и проверка её формы."""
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

    def test_edit_tree_then_map_filter_sum_merge_and_clear(self):
        """Меню 2–4, 10–14 — поиск, изменение, Map, Where, Reduce, слияние и очистка."""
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

    def test_invalid_input_preserves_generated_keys(self):
        """Меню 1, 5, 6 — ошибочный ввод сохраняет сгенерированные ключи."""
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
        """Меню 5, 6, 4 — повторяемость генерации и конец ввода при вставке."""
        lines = ("5", "10", "-1000000", "1000000", "99", "6", "4")
        first = run_console(*lines)
        self.assertEqual(first, run_console(*lines))
        self.assertIn("Узлов: 10", first)
        self.assertNotIn("Ошибка:", first)

    def test_malformed_keys_and_values_preserve_tree(self):
        """Меню 1, 4, 9 — ошибки в ключах и значениях сохраняют исходное дерево."""
        output = run_console(
            "4", "-2", "20", "4", "-3", "30",
            "1", "8 4=40", "4", "5", "ошибка", "9", "4:- 6:4",
            "6", "6", "0",
        )
        self.assertEqual(output.count("Ошибка:"), 3)
        self.assertEqual(output.count("Обход: -3=30 -2=20"), 2)

    def test_batch_duplicates_and_merge_without_mutation(self):
        """Меню 1, 13 — подсчёт дубликатов и слияние без изменения исходного дерева."""
        output = run_console("1", "3 2 3 1", "13", "4 3", "6", "0")
        self.assertIn("Добавлено: 3, дубликатов: 1", output)
        self.assertIn("Ключи различаются", output)
        self.assertIn("Слияние: 1=1 2=2 3=3 4=4", output)
        self.assertIn("Обход: 1=1 2=2 3=3\n", output)

    def test_empty_second_tree(self):
        """Меню 9, 13 — вхождение и слияние с пустым деревом."""
        output = run_console("1", "5", "9", "", "13", "", "0")
        self.assertIn("Поддерево найдено", output)
        self.assertIn("Слияние: 5=5", output)
        self.assertNotIn("Ошибка:", output)

    def test_set_operations_with_duplicates_and_empty_input(self):
        """Меню 7 — операции над множествами с повторами и пустым вводом."""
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
    unittest.main(verbosity=2)
