"""Keep the offline profiler's units, subsets and sampling rules explicit."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools' / 'visibility'))
from frame_report import percentile, report
from compare import compare


class FrameReport(unittest.TestCase):
    header = 'frame,view,shots,ms,wait_ms,solid,sky_tiles,lamp_tiles,pole_tiles,live_tiles,setup_cpu,film_gpu\n'
    samples = ('40,play,0,300,200,0,1,1,4,2,99,3\n'
               '41,play,0,25,16,1,0,0,0,1,1,2\n'
               '42,play,1,26,18,0,0,1,0,2,1,2\n'
               '43,menu,1,10,2,1,0,0,0,2,1,1\n')

    def read(self, text):
        with tempfile.TemporaryDirectory() as temp, redirect_stdout(StringIO()) as output:
            path = Path(temp) / 'trace.csv'
            path.write_text(text)
            report(path, 40, 25, 1)
            return output.getvalue()

    def test_samples(self):
        text = self.read(self.header+self.samples)
        self.assertIn('play: 2 frames, 1 over 25 ms', text)
        self.assertIn('menu: 1 frame, 0 over 25 ms', text)
        self.assertIn('shot frames (subset): 1 frame', text)
        self.assertIn('sky 0, lamp 1, pole 0, live 3', text)
        self.assertIn('GPU elapsed queries', text)
        sparse = self.samples.replace('42,','44,').replace('43,','47,')
        self.assertNotIn('shot frames', self.read(self.header+sparse))
        self.assertEqual(percentile(range(1,101),95),95)

    def test_film(self):
        text = self.read('frame,effect,first,changed,pixels,full_ms,without_ms,difference_ms\n'
                         '50,mist,0,50,200,2,3,-1\n60,mist,1,0,200,4,1,3\n')
        self.assertIn('visible in 1/2', text)
        self.assertIn('25.00%', text)
        self.assertIn('-1.000', text)
        self.assertIn('median delta +3.000', text)

    def test_failures(self):
        for text in ('frame,view,ms\n', self.header, self.header+'55,play,1,2\n',
                     self.header+self.samples.replace('26,','NaN,')):
            with self.assertRaises(ValueError):
                self.read(text)


class SurveyComparison(unittest.TestCase):
    def test_internal_samples(self):
        with tempfile.TemporaryDirectory() as temp, redirect_stdout(StringIO()) as output:
            first, second = (Path(temp)/name for name in ('normal','reference'))
            for capture in (first, second):
                capture.with_suffix('.csv').write_text(
                    'frame,view,x,z,yaw,pitch,sceneWidth,sceneHeight\n0,view,1,2,3,4,2,1\n')
            depth = bytes(range(8))
            first.with_suffix('.rgba').write_bytes(depth+bytes([238,241]))
            other = second.with_suffix('.rgba')
            other.write_bytes(depth+bytes([239,241]))
            compare(first,second,64,1,True)
            self.assertIn('2 exact depth samples, 1 mask',output.getvalue())
            with self.assertRaisesRegex(ValueError,'1/255'):
                compare(first,second,64,0,True)
            other.write_bytes(depth+bytes([238,243]))
            with self.assertRaisesRegex(ValueError,'2/255'):
                compare(first,second,64,1,True)
            other.write_bytes(bytes(8)+bytes([238,241]))
            with self.assertRaisesRegex(ValueError,'depth'):
                compare(first,second,64,255,True)
            other.write_bytes(depth)
            with self.assertRaisesRegex(ValueError,'Short read'):
                compare(first,second,64,1,True)


if __name__=='__main__':
    unittest.main()
