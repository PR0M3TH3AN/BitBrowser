from pathlib import Path
import runpy
import unittest

summarize = runpy.run_path(str(Path(__file__).resolve().parents[2] / 'tools' / 'xr-stats.py'))['summarize']


class Counters(unittest.TestCase):
    def test_filter_and_deduplicate(self):
        low = 'L 12-01 15:15:10.100 123 125 I VrApi : FPS=36/72,Stale=36,Fov=0,App=14.2ms,GPU%=0.6,CPU%=0.32(W0.8)'
        high = '12-01 15:15:11.100 123 125 I VrApi : FPS=72/72,Stale=0,App=7ms'
        rows = [low, high, low, low.replace('123', '246').replace('36/72', '45/90'), 'page title']
        self.assertEqual(set(summarize(rows)), {72, 90})
        result = summarize(rows, 123)
        self.assertEqual(set(result), {72})
        self.assertEqual(result[72]['samples'], 2)
        self.assertEqual(result[72]['at_or_below_half'], 1)
        self.assertEqual(result[72]['fps']['median'], 54)
        self.assertEqual(result[72]['GPU%']['n'], 1)
        self.assertEqual(result[72]['CPU%']['median'], .32)
        self.assertEqual(result[72]['Fov']['max'], 0)
        self.assertEqual(result[72]['Stale']['min'], 0)
        self.assertEqual(summarize(['console: FPS=33/72,Stale=39']), {})


if __name__ == '__main__':
    unittest.main()
