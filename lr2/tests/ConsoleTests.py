import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


APP = Path(sys.argv.pop(1)).resolve()


def run_app(*arguments, commands=""):
    return subprocess.run(
        [str(APP), *arguments],
        input=commands,
        encoding="utf-8",
        capture_output=True,
        timeout=30,
    )


class ConsoleTests(unittest.TestCase):
    def test_route_word_crosses_into_short_twentieth_page(self):
        result = run_app(commands="16\n7\n19\n7\n20\n9\nплатформе\n0\n")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("Проверка пройдена. Рассказ открыт.", result.stdout)
        self.assertIn("[OK] «ФОТОАТЕЛЬЕ» — 9, 12", result.stdout)
        self.assertIn("платформ\n", result.stdout)
        self.assertIn("Страница 20 (лимит 75 симв.)\nе. Все", result.stdout)
        self.assertIn("платформе — страницы 19, 20", result.stdout)

    def test_story_checks_both_indexes_and_keeps_selected_structure(self):
        result = run_app(commands="5\n2\n15\n7\n4\n7\n5\n9\nЁЖ!\n0\n")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("Указатели совпадают", result.stdout)
        self.assertEqual(result.stdout.count("[OK]"), 6)
        self.assertIn("[OK] радиоприёмник — 4, 5", result.stdout)
        self.assertIn("Проверка пройдена. Рассказ открыт.", result.stdout)
        self.assertRegex(result.stdout, r"Хеш-таблица\. Слов в тексте: \d+, страниц: 11, слов в указателе: 184")
        self.assertIn("радиоприём\n", result.stdout)
        self.assertIn("Страница 5 (лимит 160 симв.)\nник. По", result.stdout)
        self.assertIn("ёж — страницы 2, 7, 8", result.stdout)

    def test_build_and_switch_structure(self):
        result = run_app(commands="4\n16\n7\n1\nКот кит кот кот дом кит\n\n8\n"
                                  "5\n2\n8\n9\nКОТ!\n9\nлиса\n7\n0\n10\n0\n")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.count("дом — 2\n"), 2)
        self.assertEqual(result.stdout.count("кот — 1, 2\n"), 2)
        self.assertIn("кот — страницы 1, 2", result.stdout)
        self.assertIn("Слово «лиса» не найдено", result.stdout)
        self.assertIn("Страница 1 (лимит 8 симв.)\nКот кит", result.stdout)
        self.assertIn("Указатели совпадают. Слов: 3, запросов: 6", result.stdout)

    def test_invalid_layout_keeps_index(self):
        result = run_app(commands="1\nкот\n\n4\n2\n100\n8\n0\n")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("Ошибка: Ширина строки", result.stdout)
        self.assertIn("кот — 1\n", result.stdout)

    def test_load_utf8_file(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "words in file.txt"
            path.write_bytes("ЁЖ\r\nкот".encode("utf-8"))
            invalid = Path(folder) / "invalid.txt"
            invalid.write_bytes(b"\xc3")
            result = run_app(commands=f"2\n{folder}/missing.txt\n2\n{path}\n"
                                      f"2\n{folder}\n2\n{invalid}\n6\n8\n0\n")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("Ошибка: Не удалось открыть", result.stdout)
        self.assertIn("Ошибка: Не удалось прочитать", result.stdout)
        self.assertIn("Ошибка: Текст должен быть в кодировке UTF-8", result.stdout)
        self.assertIn("ЁЖ\nкот", result.stdout)
        self.assertIn("ёж — 1\n", result.stdout)
        self.assertIn("кот — 1\n", result.stdout)

    def test_crlf_console_input(self):
        result = run_app(commands="1\r\nкот\r\n\r\n8\r\n0\r\n")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("кот — 1\n", result.stdout)

    def test_generator_is_repeatable(self):
        commands = "3\n20\n4\n2\n4\n7\n6\n8\n0\n"
        first = run_app(commands=commands)
        second = run_app(commands=commands)
        self.assertEqual(first.returncode, 0, first.stderr)
        self.assertEqual(second.returncode, 0, second.stderr)
        self.assertEqual(first.stdout, second.stdout)
        self.assertIn("Слов в тексте: 20", first.stdout)

    def test_repeat_tests_from_menu(self):
        result = run_app(commands="11\n11\n0\n")
        self.assertEqual(result.returncode, 0, result.stderr)
        reports = [line for line in result.stdout.splitlines() if line.startswith("Пройдено:")]
        self.assertEqual(len(reports), 2)
        self.assertEqual(reports[0], reports[1])
        self.assertEqual(result.stdout.count("=== TextLayout / Пустой текст ==="), 2)
        self.assertNotIn("[FAIL]", result.stdout)

    def test_non_interactive_commands(self):
        help_result = run_app("--help")
        self.assertEqual(help_result.returncode, 0, help_result.stderr)
        self.assertIn("app benchmark", help_result.stdout)
        tests_result = run_app("tests")
        self.assertEqual(tests_result.returncode, 0, tests_result.stdout)
        self.assertIn("ошибок: 0", tests_result.stdout)
        invalid = run_app("benchmark", "unknown")
        self.assertEqual(invalid.returncode, 2)
        self.assertIn("Ошибка", invalid.stderr)


if __name__ == "__main__":
    unittest.main()
