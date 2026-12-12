import csv,importlib.util,json,tempfile,unittest
from pathlib import Path
root=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('manual',root/'tools/build_manual.py');manual=importlib.util.module_from_spec(spec);spec.loader.exec_module(manual)
class ReportTest(unittest.TestCase):
 def test_valid_and_invalid_measurements(self):
  # Synthetic rows are used only in this temporary validation fixture.
  rows=[dict(type=t,name='TEST',voices=v,profile=p,rate=48000,buffer=128,mean_percent=1,p99_percent=2,max_percent=3,peak=.5) for t in range(1,24) for v in (1,8) for p in ('normal','mobile')]
  rows += [dict(type=24,name='TEST CONTEXT',voices=v,profile='contexte',rate=48000,buffer=128,mean_percent=1,p99_percent=2,max_percent=3,peak=.5) for v in (1,8)]
  with tempfile.TemporaryDirectory() as d:
   data=Path(d)/'fixture.csv';out=Path(d)/'guide.html'
   def save(r):
    with data.open('w',newline='') as f:w=csv.DictWriter(f,fieldnames=rows[0]);w.writeheader();w.writerows(r)
   save(rows);page=manual.build(data,out);self.assertEqual(page.count('<article>'),23);self.assertIn('LPG',page);self.assertIn('Saturation a memoire',page);self.assertIn('const measurements=',page);self.assertNotIn('src="https://',page);self.assertIn('128 echantillons',page)
   save(rows[:-1]);self.assertRaises(ValueError,manual.read_measurements,data)
   rows[0]['mean_percent']='nan';save(rows);self.assertRaises(ValueError,manual.read_measurements,data)
if __name__=='__main__':unittest.main()
