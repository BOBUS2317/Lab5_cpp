"""Build Lab5 by patching a copy of the Lab4 report, preserving its formatting."""
from argparse import ArgumentParser
from copy import deepcopy
from hashlib import sha256
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import json
from lxml import etree as ET
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
parser = ArgumentParser(description=__doc__)
parser.add_argument('--template', type=Path, default=ROOT.parent / 'Lab4_cpp/Отчёт_ЛБ4_Миков.docx')
args = parser.parse_args()
reference = args.template
reference_hash = sha256(reference.read_bytes()).hexdigest()
with ZipFile(reference) as archive:
    parts = {name: archive.read(name) for name in archive.namelist()}
W = 'http://schemas.openxmlformats.org/wordprocessingml/2006/main'
R = 'http://schemas.openxmlformats.org/officeDocument/2006/relationships'
NS = {'w': W, 'r': R, 'wp': 'http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing',
      'a': 'http://schemas.openxmlformats.org/drawingml/2006/main',
      'pic': 'http://schemas.openxmlformats.org/drawingml/2006/picture'}
def q(tag):
    return '{' + W + '}' + tag

document = ET.fromstring(parts['word/document.xml'])
body = document.find(q('body'))
paragraphs = body.findall(q('p'))
templates = {i: deepcopy(paragraphs[i]) for i in [31, 32, 33, 40, 41, 57, 58, 71, 74, 75]}
assert 'Приложение 1' in ''.join(templates[74].itertext())
# Preserve every property on the title; change only the two text slots.
for index, old, new in [
    (13, '№4', '№5'),
    (17, 'КОНТЕЙНЕРЫ И ИТЕРАТОРЫ. ИНТЕГРАЦИЯ BOOST', 'УПРАВЛЕНИЕ РЕСУРСАМИ И SMART POINTERS'),
]:
    nodes = paragraphs[index].findall('.//' + q('t'))
    value = ''.join(n.text or '' for n in nodes)
    assert old in value
    nodes[0].text = value.replace(old, new)
    for node in nodes[1:]:
        node.text = ''
section = body.find(q('sectPr'))
for child in list(body)[31:]:
    body.remove(child)

def paragraph(text, source=41):
    """Clone both paragraph and run formatting from an observed source pattern."""
    original = templates[source]
    item = deepcopy(original)
    run = deepcopy(original.find(q('r')))
    for child in list(item):
        if child.tag != q('pPr'):
            item.remove(child)
    for child in list(run):
        if child.tag != q('rPr'):
            run.remove(child)
    node = ET.SubElement(run, q('t'))
    node.set('{http://www.w3.org/XML/1998/namespace}space', 'preserve')
    node.text = text
    item.append(run)
    body.append(item)
    return item

relations = ET.fromstring(parts['word/_rels/document.xml.rels'])
PR = 'http://schemas.openxmlformats.org/package/2006/relationships'
screenshots = json.loads((ROOT / 'docs/evidence/screenshots.json').read_text())
def picture(filename, caption, index):
    item = deepcopy(templates[57])
    image_path = ROOT / 'docs/evidence' / filename
    width = int(item.find('.//wp:extent', NS).get('cx'))
    with Image.open(image_path) as image:
        left, top, crop_width, crop_height = screenshots[filename]['crop']
        assert 0 <= left < left + crop_width <= image.width
        assert 0 <= top < top + crop_height <= image.height
        height = round(width * crop_height / crop_width)
        # Native Word cropping: retain the original screenshot bytes without
        # resampling, recompression or painting over any page content.
        fill = item.find('.//pic:blipFill', NS)
        crop = ET.Element('{' + NS['a'] + '}srcRect')
        for key, value in {
            'l': left / image.width, 't': top / image.height,
            'r': (image.width - left - crop_width) / image.width,
            'b': (image.height - top - crop_height) / image.height,
        }.items():
            crop.set(key, str(round(value * 100000)))
        fill.insert(1, crop)
    for node in item.findall('.//wp:extent', NS) + item.findall('.//a:xfrm/a:ext', NS):
        node.set('cx', str(width))
        node.set('cy', str(height))
    rid = 'rIdLab5Image' + str(index)
    item.find('.//a:blip', NS).set('{' + R + '}embed', rid)
    item.find('.//wp:docPr', NS).set('id', str(100 + index))
    item.find('.//wp:docPr', NS).set('name', filename)
    item.find('.//pic:cNvPr', NS).set('name', filename)
    ET.SubElement(relations, '{' + PR + '}Relationship', Id=rid,
                  Type=R + '/image', Target='media/lab5-' + filename)
    parts['word/media/lab5-' + filename] = image_path.read_bytes()
    body.append(item)
    paragraph(caption, 58)

content = json.loads((ROOT / 'docs/report-content.json').read_text())
paragraph('Цель работы', 31)
paragraph(content['purpose'], 32)
paragraph('Задание', 33)
for i, text in enumerate(content['tasks'], 1):
    paragraph(f'{i}. {text}')
paragraph('Ход работы', 40)
for text in content['progress']:
    paragraph(text)
picture('ci-success.jpg', 'Рисунок 1 - Сборка и тестирование в GitHub Actions', 1)
paragraph('После успешной сборки и тестирования для тега v1.0.0 опубликован релиз с архивами '
          'lab5-1.0.0-Linux-x86_64.zip и lab5-1.0.0-Windows-AMD64.zip. Каждый архив содержит '
          'демонстрационную программу, заголовки указателей и README. Результат представлен на рисунке 2.')
picture('release.jpg', 'Рисунок 2 - Релиз проекта для Linux и Windows', 2)
paragraph('Выводы', 71)
for text in content['conclusion']:
    paragraph(text)
paragraph('Приложение 1 - Код программы', 74)
sources = ['include/unique_ptr.hpp', 'include/shared_ptr.hpp', 'src/main.cpp',
           'tests/smart_ptr_tests.cpp', 'tests/allocation_failure_test.cpp',
           'CMakeLists.txt', '.github/workflows/ci.yml']
for index, filename in enumerate(sources, 1):
    for line_index, line in enumerate((ROOT / filename).read_text().splitlines()):
        item = paragraph(line, 75)
        if index > 1 and line_index == 0:
            item.find(q('pPr')).insert(1, ET.Element(q('pageBreakBefore')))
    paragraph(f'Листинг {index} - {filename}', 58)
body.append(section)

def xml(element):
    return ET.tostring(element, xml_declaration=True, encoding='UTF-8', standalone=True)
parts['word/document.xml'] = xml(document)
parts['word/_rels/document.xml.rels'] = xml(relations)
types = ET.fromstring(parts['[Content_Types].xml'])
if not any(n.get('Extension') == 'jpg' for n in types):
    CT = 'http://schemas.openxmlformats.org/package/2006/content-types'
    ET.SubElement(types, '{' + CT + '}Default', Extension='jpg', ContentType='image/jpeg')
parts['[Content_Types].xml'] = xml(types)
settings = ET.fromstring(parts['word/settings.xml'])
update = settings.find(q('updateFields'))
if update is None:
    update = ET.SubElement(settings, q('updateFields'))
update.set(q('val'), 'true')
if settings.find(q('doNotAutoCompressPictures')) is None:
    ET.SubElement(settings, q('doNotAutoCompressPictures'))
parts['word/settings.xml'] = xml(settings)
core = ET.fromstring(parts['docProps/core.xml'])
core.find('{http://purl.org/dc/elements/1.1/}title').text = 'Лабораторная работа № 5. Управление ресурсами и Smart Pointers'
subject = core.find('{http://purl.org/dc/elements/1.1/}subject')
if subject is not None:
    subject.text = 'Управление ресурсами и Smart Pointers'
parts['docProps/core.xml'] = xml(core)
output = ROOT / 'Отчёт_ЛБ5_Миков.docx'
with ZipFile(output, 'w', ZIP_DEFLATED) as archive:
    for name, data in parts.items():
        archive.writestr(name, data)
editable = {'word/document.xml', 'word/_rels/document.xml.rels', '[Content_Types].xml',
            'word/settings.xml', 'docProps/core.xml'}
with ZipFile(reference) as original, ZipFile(output) as final:
    for name in original.namelist():
        if name not in editable:
            assert original.read(name) == final.read(name), name
assert sha256(reference.read_bytes()).hexdigest() == reference_hash
print(output)
