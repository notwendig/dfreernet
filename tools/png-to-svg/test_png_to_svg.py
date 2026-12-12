#!/usr/bin/env python3
"""Offline integration tests; all raster fixtures are generated in a temp dir."""
import hashlib
import math
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET

from PIL import Image, ImageDraw
import png_to_svg as tool

CLI = Path(__file__).with_name('png_to_svg.py')


class ConversionTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)

    def tearDown(self):
        self.temp.cleanup()

    def fixture(self, path='icon.png', partial=False):
        target = self.root / path
        target.parent.mkdir(parents=True, exist_ok=True)
        im = Image.new('RGBA', (80, 60))
        draw = ImageDraw.Draw(im)
        draw.rectangle((10, 10, 35, 45), fill=(240, 32, 16, 128 if partial else 255))
        draw.ellipse((45, 10, 70, 45), fill=(16, 96, 224, 255))
        im.save(target)
        return target

    def run_cli(self, *args, success=True):
        result = subprocess.run([sys.executable, str(CLI), *map(str, args)],
                                capture_output=True, text=True)
        if success:
            self.assertEqual(result.returncode, 0, result.stderr + result.stdout)
        else:
            self.assertNotEqual(result.returncode, 0, result.stdout)
        return result

    def render(self, svg):
        if not shutil.which('inkscape'):
            self.skipTest('Inkscape fehlt: visuelle Alpha-/Farbprüfung übersprungen')
        output = svg.with_suffix('.render.png')
        result = subprocess.run(['inkscape', str(svg), '--export-type=png',
            '--export-filename=' + str(output)], capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        with Image.open(output) as image:
            return image.convert('RGBA')

    def test_colors_aspect_ratio_bezier_and_no_raster(self):
        source = self.fixture()
        before = hashlib.sha256(source.read_bytes()).digest()
        self.run_cli(source, '--detail', 'high')
        svg = source.with_suffix('.svg')
        stats = tool.validate_svg(svg)
        root = ET.fromstring(svg.read_bytes())
        self.assertEqual(root.get('viewBox'), '0 0 80 60')
        self.assertGreater(stats['paths'], 0)
        self.assertTrue(any('c' in p.get('d', '').lower() for p in root.iter(tool.tag('path'))))
        fills = {p.get('fill').upper() for p in root.iter(tool.tag('path'))}
        self.assertIn('#F02010', fills)
        self.assertIn('#1060E0', fills)
        self.assertNotIn(b'<image', svg.read_bytes())
        self.assertNotIn(b'base64', svg.read_bytes())
        self.assertEqual(before, hashlib.sha256(source.read_bytes()).digest())
        self.run_cli('--validate', svg)

    def test_alpha_and_holes_survive_real_inkscape_render(self):
        source = self.fixture(partial=True)
        self.run_cli(source, '--detail', 'high')
        image = self.render(source.with_suffix('.svg'))
        self.assertEqual(image.size, (80, 60))
        self.assertEqual(image.getpixel((0, 0))[3], 0)
        self.assertEqual(image.getpixel((40, 30))[3], 0)
        self.assertLessEqual(abs(image.getpixel((20, 25))[3] - 128), 2)
        self.assertEqual(image.getpixel((55, 25)), (16, 96, 224, 255))
        self.assertIn(b'<mask', source.with_suffix('.svg').read_bytes())

    def test_recursive_case_insensitive_names_and_no_overwrite(self):
        first = self.fixture('input/icon.PNG')
        second = self.fixture('input/sub dir/icon.png')
        target = self.root / 'output'
        self.run_cli(self.root / 'input', '-r', '-o', target)
        self.assertTrue((target / 'icon.svg').is_file())
        self.assertTrue((target / 'sub dir/icon.svg').is_file())
        svg = target / 'icon.svg'
        svg.write_text('leave me alone')
        self.run_cli(first, '-o', svg)
        self.assertEqual(svg.read_text(), 'leave me alone')
        self.run_cli(first, '-o', svg, '--overwrite')
        tool.validate_svg(svg)
        self.assertTrue(first.exists() and second.exists())

    def test_collision_is_rejected_before_writing(self):
        a, b = self.fixture('a/same.png'), self.fixture('b/same.png')
        target = self.root / 'out'
        self.run_cli(a, b, '-o', target, success=False)
        self.assertFalse(target.exists())

    def test_monochrome_palette_speckles_and_empty_input(self):
        source = self.fixture()
        self.run_cli(source, '--mode', 'mono', '--detail', 'high')
        root = ET.fromstring(source.with_suffix('.svg').read_bytes())
        fills = {p.get('fill').upper() for p in root.iter(tool.tag('path'))}
        self.assertLessEqual(fills, {'#000000', '#FFFFFF'})
        self.run_cli(source, '--colors', '1', '--overwrite')
        root = ET.fromstring(source.with_suffix('.svg').read_bytes())
        self.assertLessEqual(len({p.get('fill') for p in root.iter(tool.tag('path'))}), 1)
        blank = self.root / 'empty.png'
        Image.new('RGBA', (1, 1)).save(blank)
        self.run_cli(blank)
        self.assertEqual(tool.validate_svg(blank.with_suffix('.svg'))['paths'], 0)
        tiny = self.root / 'tiny.png'
        Image.new('RGBA', (1, 1), (255, 0, 0, 255)).save(tiny)
        self.run_cli(tiny, '--detail', 'high')
        self.assertGreater(tool.validate_svg(tiny.with_suffix('.svg'))['paths'], 0)
        dotted = self.root / 'dots.png'
        image = Image.new('RGBA', (50, 50))
        ImageDraw.Draw(image).rectangle((10, 10, 30, 30), fill=(255, 0, 0))
        image.putpixel((40, 40), (0, 255, 0, 255));image.save(dotted)
        self.run_cli(dotted, '--speckle', '3')
        fills = {p.get('fill').upper() for p in ET.fromstring(dotted.with_suffix('.svg').read_bytes()).iter(tool.tag('path'))}
        self.assertNotIn('#00FF00', fills)

    def test_invalid_inputs_parameters_and_embedded_payloads(self):
        self.run_cli(self.root, success=False)
        source = self.fixture()
        self.run_cli(source, '--accuracy', '9', success=False)
        self.run_cli(source, '--smoothing', 'nan', success=False)
        self.run_cli(source, '--max-pixels', '10', success=False)
        for content in [
            '<image href="data:image/png;base64,abc"/>',
            '<script>alert(1)</script>',
            '<path d="M0 0L1e999 2"/>',
        ]:
            svg = f'<svg xmlns="{tool.SVG}" viewBox="0 0 1 1">{content}</svg>'
            with self.assertRaises(ValueError):
                tool.validate_svg(svg)

    def test_smoothing_reduces_nodes_and_area_filter_handles_curves(self):
        self.assertAlmostEqual(tool.path_area('M0 0L10 0L10 10L0 10Z'), 100)
        self.assertAlmostEqual(tool.path_area('M0 0C0 10 10 10 10 0L0 0Z'), 60)
        image = Image.new('RGBA', (200, 200))
        points = []
        for i in range(120):
            angle, radius = math.tau * i / 120, 60 + (i % 3) * 1.5
            points.append((100 + radius * math.cos(angle), 100 + radius * math.sin(angle)))
        ImageDraw.Draw(image).polygon(points, fill=(32, 96, 200))
        source = self.root / 'noisy.png'
        image.save(source)
        counts = []
        for smoothing in (0, 2):
            args = tool.parser().parse_args([str(source), '--detail', 'high', '--smoothing', str(smoothing)])
            counts.append(tool.validate_svg(tool.convert(source, args))['commands'])
        self.assertLess(counts[1], counts[0])


if __name__ == '__main__':
    unittest.main(verbosity=2)
