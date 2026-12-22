# Подтверждения выполнения

- `ci-summary.json` — результат запуска GitHub Actions по тегу `v1.0.0`,
  commit `92d02220e8091ebf1f2e9029553820a8716c1b7c`.
- `github-actions.log` — полный журнал этого запуска, полученный через `gh run view --log`.
- `release-summary.json` — метаданные релиза и двух ZIP-пакетов на момент его публикации.
- `ci-success.jpg`, `release.jpg` — реальные снимки страниц GitHub, снятые браузером.
- `local-release-tests.log` — CTest, локальная Release-сборка GCC.
- `local-sanitizer-tests.log` — CTest, локальная Debug-сборка Clang с ASan/UBSan.
- `demo.log` — вывод локально собранной демонстрационной программы.

CTest запускает две программы: 26 сценариев `smart_ptr_tests` и один сценарий
`allocation_failure_test`. Компиляционные проверки находятся в `static_assert`.
Данные титульного листа взяты из отчёта ЛБ4 по указанию автора.
Скриншот релиза снят до добавления документов DOCX/PDF к его вложениям.
