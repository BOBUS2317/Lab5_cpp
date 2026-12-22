"""Regenerate the report using python-docx and saved, genuine CI screenshots."""
from pathlib import Path
import json

from docx import Document
from docx.shared import Inches, Pt
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn

ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / "docs"
meta = json.loads((DOCS / "evidence/ci-summary.json").read_text())
doc = Document()
sec = doc.sections[0]
sec.top_margin = sec.bottom_margin = Inches(1)
sec.left_margin = sec.right_margin = Inches(1)
for name in ("Normal", "Title", "Heading 1", "Heading 2", "Caption"):
    style = doc.styles[name]
    style.font.name = "Times New Roman"
    fonts = style.element.get_or_add_rPr().get_or_add_rFonts()
    for key in list(fonts.attrib):
        if key.endswith("Theme"):
            del fonts.attrib[key]
    for script in ("ascii", "hAnsi", "eastAsia", "cs"):
        fonts.set(qn("w:" + script), "Times New Roman")
    style.font.color.rgb = None
    style.font.size = Pt(12 if name == "Normal" else 15 if name == "Heading 1" else 12)
    style.paragraph_format.space_after = Pt(6)
doc.styles["Normal"].paragraph_format.line_spacing = 1.1
doc.styles["Heading 1"].paragraph_format.space_before = Pt(12)
for border in doc.styles["Title"].element.xpath("./w:pPr/w:pBdr/w:bottom"):
    border.set(qn("w:val"), "nil")
footer = sec.footer.paragraphs[0]
footer.alignment = WD_ALIGN_PARAGRAPH.CENTER
field = OxmlElement("w:fldSimple")
field.set(qn("w:instr"), "PAGE")
footer._p.append(field)

def p(text, style=None):
    return doc.add_paragraph(text, style)

def h(text):
    doc.add_heading(text, level=1)

def picture(name, caption):
    path = DOCS / "evidence" / name
    para = p("")
    para.paragraph_format.keep_with_next = True
    para.add_run().add_picture(str(path), width=Inches(6.45))
    cap = p(caption, "Caption")
    cap.alignment = WD_ALIGN_PARAGRAPH.CENTER

for text in [
    "МИНИСТЕРСТВО НАУКИ И ВЫСШЕГО ОБРАЗОВАНИЯ РОССИЙСКОЙ ФЕДЕРАЦИИ",
    "федеральное государственное автономное образовательное учреждение высшего образования",
    "НАЦИОНАЛЬНЫЙ ИССЛЕДОВАТЕЛЬСКИЙ ТОМСКИЙ ПОЛИТЕХНИЧЕСКИЙ УНИВЕРСИТЕТ",
    "Инженерная школа информационных технологий и робототехники",
    "Отделение информационных технологий",
    "Направление информатика и вычислительная техника",
]:
    para = p(text)
    para.alignment = WD_ALIGN_PARAGRAPH.CENTER
para = p("Отчёт\nпо лабораторной работе №5\nпо дисциплине\n«Программирование на C++»")
para.alignment = WD_ALIGN_PARAGRAPH.CENTER
para.paragraph_format.space_before = Pt(35)
para.paragraph_format.space_after = Pt(20)
para = p("УПРАВЛЕНИЕ РЕСУРСАМИ И SMART POINTERS")
para.alignment = WD_ALIGN_PARAGRAPH.CENTER
para.runs[0].bold = True
para.paragraph_format.space_after = Pt(36)
p("Выполнил:\nСтудент группы 8В51Т ______________ К.Д. Миков")
p("Проверил:\nАссистент ОИТ ИШИТР ______________ В.Д. Тарасенко")
para = p("Томск 2026")
para.alignment = WD_ALIGN_PARAGRAPH.CENTER
para.paragraph_format.space_before = Pt(28)
doc.add_page_break()

h("Цель работы")
p("Получить практические навыки управления ресурсами в C++ на основе идиомы RAII. "
  "Реализовать собственные аналоги std::unique_ptr и std::shared_ptr, обеспечивающие "
  "автоматическое управление временем жизни динамически выделенных объектов.")
h("Задание")
for text in [
    "Разработать UniquePtr<T, Deleter>: хранение сырого указателя, пустой конструктор, конструктор от указателя, деструктор, запрет копирования, перемещающие конструктор и присваивание. Реализовать get, release, reset, swap, операторы *, -> и bool, поддержку пользовательского удалителя.",
    "Разработать SharedPtr<T> и отдельный ControlBlock с числом владельцев, указателем на объект и механизмом удаления. Реализовать конструкторы, деструктор, копирование и перемещение, get, use_count, reset, swap, операторы *, -> и bool. Удалять объект только после отказа последнего владельца.",
    "Написать тесты пустых состояний, владения, доступа, копирования, перемещения, счётчика владельцев, самоприсваивания, освобождения ресурсов, пользовательского удалителя и обработки исключений. Проверить запрет копирования UniquePtr на этапе компиляции.",
    "Собрать и протестировать проект в GitHub Actions для двух ОС и опубликовать собранную программу отдельным релизом.",
]:
    p(text, "List Number")
h("Ход работы")
doc.add_heading("1. Структура проекта и RAII", level=2)
p("Создан CMake-проект на C++20. Шаблонные классы находятся в заголовках include/unique_ptr.hpp "
  "и include/shared_ptr.hpp. Демонстрация находится в src/main.cpp, проверки - в tests/. "
  "Создание владельца связывает время жизни ресурса со временем жизни объекта-указателя. "
  "Деструкторы освобождают ресурсы и при обычном выходе из области видимости, и при раскрутке стека из-за исключения.")
doc.add_heading("2. Единоличное владение", level=2)
p("UniquePtr хранит T* и удалитель по значению. Конструктор копирования и копирующее присваивание "
  "объявлены = delete. Перемещающий конструктор переносит удалитель, затем получает указатель "
  "через release(). Исходный владелец становится пустым. При перемещающем присваивании сначала "
  "удаляется старый ресурс старым удалителем; после этого переносятся новый удалитель и указатель. "
  "Проверка this != &other сохраняет корректность самоперемещения.")
p("get() возвращает адрес без передачи владения. release() обнуляет внутренний указатель и "
  "возвращает ресурс вызывающему коду: далее его нужно удалить или передать новому владельцу. "
  "reset() заменяет ресурс и удаляет предыдущий. swap() обменивает и указатели, и удалители. "
  "Операторы * и -> предоставляют доступ к объекту, explicit operator bool проверяет наличие ресурса.")
p("Пользовательский удалитель позволяет закрывать FILE* через fclose или выполнять дополнительные "
  "действия перед delete. Проверены удалители с состоянием, удалитель без копирования и указатель "
  "на функцию. Перемещение и обмен удалителя должны быть noexcept; его вызов не должен выбрасывать исключения.")
doc.add_heading("3. Совместное владение", level=2)
p("SharedPtr хранит адрес объекта и адрес ControlBlock. В блоке находятся owners, object и "
  "указатель на функцию deleter. Первый владелец устанавливает owners = 1. Копирование увеличивает "
  "счётчик; перемещение переносит оба адреса, не увеличивая его. Деструктор уменьшает owners. "
  "При достижении нуля удаляется управляющий блок, деструктор которого освобождает объект.")
p("Копирующее присваивание построено по схеме copy-and-swap. Временная копия увеличивает число "
  "владельцев источника, обмен передаёт новое владение получателю, а уничтожение временного "
  "объекта освобождает предыдущее владение. Это корректно и при самоприсваивании. reset() "
  "обменивает состояние с пустым объектом. Пустое состояние имеет get() == nullptr и use_count() == 0.")
p("Если выделение ControlBlock выбрасывает исключение, конструктор SharedPtr удаляет переданный "
  "объект и повторно выбрасывает исключение. Это необходимо, потому что деструктор ещё не "
  "сконструированного SharedPtr не вызывается.")
doc.add_heading("4. Юнит-тестирование", level=2)
p("Реализовано 26 сценариев smart_ptr_tests и отдельный allocation_failure_test. CTest регистрирует "
  "две тестовые программы. CHECK выбрасывает исключение при нарушении условия, поэтому проверки "
  "сохраняются в Release. Счётчики уничтоженных объектов проверяют однократное освобождение ресурсов.")
table = doc.add_table(rows=1, cols=2)
table.style = "Table Grid"
table.rows[0].cells[0].text = "Группа проверок"
table.rows[0].cells[1].text = "Проверяемый результат"
header = OxmlElement("w:tblHeader")
table.rows[0]._tr.get_or_add_trPr().append(header)
for cell in table.rows[0].cells:
    cell.paragraphs[0].runs[0].bold = True
for a, b in [
    ("Пустые указатели и доступ", "get, *, ->, bool; нулевой use_count у пустого SharedPtr"),
    ("UniquePtr", "Перемещение, обнуление источника, release, reset, swap, уничтожение старого ресурса"),
    ("Пользовательские удалители", "Состояние переносится и обменивается вместе с ресурсом; FILE* закрывается"),
    ("SharedPtr", "Копирование увеличивает счётчик, перемещение сохраняет число владельцев; последний владелец удаляет ресурс"),
    ("Присваивание", "Замена ресурса, пустой источник, общий управляющий блок, копирующее и перемещающее самоприсваивание"),
    ("Исключения", "Освобождение при раскрутке стека; сохранение ресурса оставшимся владельцем; отказ выделения ControlBlock"),
    ("Компиляция", "static_assert запрещает копирование UniquePtr и проверяет свойства перемещения"),
]:
    cells = table.add_row().cells
    cells[0].text, cells[1].text = a, b
p("Для инъекции отказа в отдельной тестовой программе заменён operator new и отключена оптимизация "
  "этого теста: стандарт разрешает устранять вызовы заменяемого аллокатора. Основная программа "
  "и 26 сценариев собираются в Release. Проверка FILE* использует fopen_s на MSVC и fopen на остальных платформах.")
doc.add_heading("5. Демонстрация и локальная проверка", level=2)
p("Программа показывает перемещение UniquePtr, замену ресурса через reset, копирование и "
  "перемещение SharedPtr, уменьшение счётчика с двух владельцев до одного и вызов пользовательского "
  "удалителя при исключении. В выводе для каждого Resource видны создание и однократное уничтожение.")
for line in (DOCS / "evidence/demo.log").read_text().splitlines():
    para = p(line)
    para.paragraph_format.space_after = Pt(0)
    para.paragraph_format.line_spacing = 1
    para.runs[0].font.name = "Courier New"
    para.runs[0].font.size = Pt(9)
p("Локально выполнены CMake-сборка Release, CTest и упаковка ZIP. Дополнительно выполнена "
  "Debug-сборка Clang с AddressSanitizer, UndefinedBehaviorSanitizer и проверкой утечек: обе "
  "тестовые программы завершились успешно. Логи сохранены в docs/evidence/.")
doc.add_heading("6. GitHub Actions и релиз", level=2)
p("Workflow .github/workflows/ci.yml выполняет сборку, CTest, демонстрацию и CPack для "
  "ubuntu-latest и windows-latest. Отдельная задача Linux ASan and UBSan проверяет память. "
  "Пакеты и журналы тестов сохраняются в артефактах. При теге v* задача публикации ждёт "
  "успеха всех проверок и создаёт GitHub Release с двумя ZIP-пакетами.")
p("Проверенный запуск CI: " + meta["url"])
p("Результат: " + meta["conclusion"] + ". Сборки Linux и Windows и задача санитайзеров завершены успешно.")
picture("ci-success.jpg", "Рисунок 1 - Успешные сборки и тесты Linux и Windows, проверка ASan/UBSan")
p("Релиз v1.0.0: https://github.com/BOBUS2317/Lab5_cpp/releases/tag/v1.0.0")
picture("release.jpg", "Рисунок 2 - Опубликованный релиз с ZIP-пакетами для Linux и Windows")
h("Вывод")
p("Реализованы UniquePtr<T, Deleter> и SharedPtr<T> с автоматическим управлением временем жизни "
  "одиночных объектов. Проверены передача единоличного владения, совместное владение на основе "
  "счётчика ссылок, пользовательские удалители и освобождение ресурсов при исключениях. "
  "Сборка и тестирование выполнены для Linux и Windows; собранные программы опубликованы релизом.")
p("Реализация представляет учебное подмножество стандартных указателей. Не предусмотрены "
  "атомарный счётчик, WeakPtr, разрыв циклического владения и специализации массивов. "
  "Нельзя независимо передавать один сырой указатель двум владельцам или разыменовывать "
  "пустой указатель. reset(get()) у UniquePtr специально реализован как безопасная пустая операция.")
h("Приложение. Исходный код")
p("Ниже приведены реализации, демонстрация, тесты, конфигурация сборки и workflow. "
  "Репозиторий: https://github.com/BOBUS2317/Lab5_cpp")
for filename in ["include/unique_ptr.hpp", "include/shared_ptr.hpp", "src/main.cpp", "tests/smart_ptr_tests.cpp", "tests/allocation_failure_test.cpp", "CMakeLists.txt", ".github/workflows/ci.yml"]:
    doc.add_heading(filename, level=2)
    for line in (ROOT / filename).read_text().splitlines():
        para = p(line or " ")
        para.paragraph_format.space_after = Pt(0)
        para.paragraph_format.line_spacing = 1
        para.paragraph_format.widow_control = False
        run = para.runs[0]
        run.font.name = "Courier New"
        run.font.size = Pt(8)

doc.core_properties.title = "Лабораторная работа №5. Управление ресурсами и Smart Pointers"
doc.core_properties.author = "К.Д. Миков"
doc.save(DOCS / "Отчёт_ЛБ5_Миков.docx")
print(DOCS / "Отчёт_ЛБ5_Миков.docx")
